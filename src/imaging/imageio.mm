#include "photoinfo.h"

#include <QColorSpace>
#include <QFile>
#include <QImage>
#include <QScopeGuard>
#include <QString>

#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <QuickLookThumbnailing/QuickLookThumbnailing.h>

#include <sys/stat.h>

#include <memory>

namespace Imaging {

static QSize uprightSize(NSDictionary *info, id width, id height)
{
    const QSize size([width intValue], [height intValue]);
    return [info[(NSString *)kCGImagePropertyOrientation] intValue] >= 5 ? size.transposed() : size;
}

namespace {
QImage pixels(CGImageRef image)
{
    QImage result(int(CGImageGetWidth(image)), int(CGImageGetHeight(image)),
                  QImage::Format_RGBA8888_Premultiplied);
    if (result.isNull())
        return {};
    auto space = CGColorSpaceCreateWithName(kCGColorSpaceDisplayP3);
    if (!space)
        return {};
    auto context = CGBitmapContextCreate(result.bits(), result.width(), result.height(), 8,
                                         result.bytesPerLine(), space,
                                         kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if (!context)
        return {};
    CGContextSetBlendMode(context, kCGBlendModeCopy);
    CGContextDrawImage(context, CGRectMake(0, 0, result.width(), result.height()), image);
    CGContextRelease(context);
    result.setColorSpace(QColorSpace::DisplayP3);
    return result;
}
}

QImage cloudThumbnail(const QString &path, QSize bounds)
{
    struct stat info;
    if (stat(QFile::encodeName(path).constData(), &info) || !(info.st_flags & SF_DATALESS))
        return {};
    @autoreleasepool {
        auto *request = [[[QLThumbnailGenerationRequest alloc]
              initWithFileAtURL:[NSURL fileURLWithPath:path.toNSString()]
                           size:bounds.toCGSize()
                          scale:1
            representationTypes:QLThumbnailGenerationRequestRepresentationTypeThumbnail] autorelease];
        // The answer may come after the wait has ended, so it owns what it writes to.
        const auto found = std::make_shared<QImage>();
        auto *done = dispatch_semaphore_create(0);
        [QLThumbnailGenerator.sharedGenerator
            generateBestRepresentationForRequest:request
                               completionHandler:^(QLThumbnailRepresentation *thumbnail, NSError *) {
                                   if (thumbnail)
                                       *found = pixels(thumbnail.CGImage);
                                   dispatch_semaphore_signal(done);
                               }];
        const bool answered = !dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC));
        if (!answered)
            [QLThumbnailGenerator.sharedGenerator cancelRequest:request];
        dispatch_release(done);
        return answered ? *found : QImage();
    }
}

// Use the system's composite image for layered files. Render HDR into the viewer's SDR space.
// With stored, return only a thumbnail that is already in the file.
QImage decodeImageIO(const QString &path, QSize bounds, QSize *originalSize, bool stored)
{
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
        auto source = CGImageSourceCreateWithURL((CFURLRef)url, nullptr);
        if (!source)
            return {};
        const auto releaseSource = qScopeGuard([&] { CFRelease(source); });
        auto properties = CGImageSourceCopyPropertiesAtIndex(source, 0, nullptr);
        if (!properties)
            return {};
        const auto releaseProperties = qScopeGuard([&] { CFRelease(properties); });
        NSDictionary *info = (NSDictionary *)properties;
        const auto size = uprightSize(info, info[(NSString *)kCGImagePropertyPixelWidth],
                                      info[(NSString *)kCGImagePropertyPixelHeight]);
        if (size.isEmpty() || qint64(size.width()) * size.height() > 128'000'000)
            return {};
        const auto target = bounds.isEmpty() ? size
            : size.boundedTo(size.scaled(bounds, Qt::KeepAspectRatio));
        NSDictionary *options = @{
            (NSString *)kCGImageSourceCreateThumbnailFromImageAlways: @(!stored),
            (NSString *)kCGImageSourceCreateThumbnailWithTransform: @YES,
            (NSString *)kCGImageSourceThumbnailMaxPixelSize: @(qMax(target.width(), target.height()))
        };
        auto image = CGImageSourceCreateThumbnailAtIndex(source, 0, (CFDictionaryRef)options);
        if (!image)
            return {};
        const auto releaseImage = qScopeGuard([&] { CGImageRelease(image); });
        const auto result = pixels(image);
        if (result.isNull())
            return {};
        if (originalSize)
            *originalSize = size;
        return result;
    }
}

PhotoInfo readImageIO(const QString &path)
{
    PhotoInfo result;
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
        auto source = CGImageSourceCreateWithURL((CFURLRef)url, nullptr);
        if (!source)
            return result;
        const auto releaseSource = qScopeGuard([&] { CFRelease(source); });
        auto properties = CGImageSourceCopyPropertiesAtIndex(source, 0, nullptr);
        if (!properties)
            return result;
        const auto releaseProperties = qScopeGuard([&] { CFRelease(properties); });
        NSDictionary *info = (NSDictionary *)properties;
        NSDictionary *tiff = info[(NSString *)kCGImagePropertyTIFFDictionary];
        NSDictionary *exif = info[(NSString *)kCGImagePropertyExifDictionary];
        NSDictionary *gps = info[(NSString *)kCGImagePropertyGPSDictionary];
        result.size = uprightSize(info, info[(NSString *)kCGImagePropertyPixelWidth],
                                  info[(NSString *)kCGImagePropertyPixelHeight]);
        if (result.size.isEmpty()) { // A RAW that Apple can't develop.
            result.size = uprightSize(info, exif[(NSString *)kCGImagePropertyExifPixelXDimension],
                                      exif[(NSString *)kCGImagePropertyExifPixelYDimension]);
        }
        const auto text = [](id value) {
            return QString::fromNSString([value description]).trimmed();
        };
        result.make = text(tiff[(NSString *)kCGImagePropertyTIFFMake]);
        result.model = text(tiff[(NSString *)kCGImagePropertyTIFFModel]);
        result.lens = text(exif[(NSString *)kCGImagePropertyExifLensModel]);
        result.taken = exifDateText(text(exif[(NSString *)kCGImagePropertyExifDateTimeOriginal]));
        id iso = exif[(NSString *)kCGImagePropertyExifISOSpeedRatings];
        if ([iso isKindOfClass:NSArray.class])
            iso = [iso firstObject];
        // Newer Canon bodies report only the later EXIF sensitivity tags.
        if (!iso)
            iso = exif[(NSString *)kCGImagePropertyExifISOSpeed];
        if (!iso)
            iso = exif[(NSString *)kCGImagePropertyExifRecommendedExposureIndex];
        result.iso = text(iso);
        if (const double f = [exif[(NSString *)kCGImagePropertyExifFNumber] doubleValue]; f > 0)
            result.aperture = apertureText(f);
        if (const double t = [exif[(NSString *)kCGImagePropertyExifExposureTime] doubleValue]; t > 0)
            result.shutter = shutterText(t);
        NSNumber *latitude = gps[(NSString *)kCGImagePropertyGPSLatitude];
        NSNumber *longitude = gps[(NSString *)kCGImagePropertyGPSLongitude];
        if (latitude && longitude) {
            result.place = placeAt(latitude.doubleValue,
                                   text(gps[(NSString *)kCGImagePropertyGPSLatitudeRef]),
                                   longitude.doubleValue,
                                   text(gps[(NSString *)kCGImagePropertyGPSLongitudeRef]));
        }
    }
    return result;
}

} // namespace Imaging
