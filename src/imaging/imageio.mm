#include "photoinfo.h"

#include <QColorSpace>
#include <QImage>
#include <QScopeGuard>
#include <QString>

#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

namespace Imaging {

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
        QSize size([info[(NSString *)kCGImagePropertyPixelWidth] intValue],
                   [info[(NSString *)kCGImagePropertyPixelHeight] intValue]);
        if (size.isEmpty() || qint64(size.width()) * size.height() > 128'000'000)
            return {};
        if ([info[(NSString *)kCGImagePropertyOrientation] intValue] >= 5)
            size.transpose();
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
        const auto text = [](id value) {
            return QString::fromNSString([value description]).trimmed();
        };
        result.camera = cameraText(text(tiff[(NSString *)kCGImagePropertyTIFFMake]),
                                   text(tiff[(NSString *)kCGImagePropertyTIFFModel]));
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
        // Cameras without a fix can write exact zeros.
        if (latitude && longitude && (latitude.doubleValue || longitude.doubleValue)) {
            result.gps = QString("%1° %2, %3° %4")
                .arg(latitude.doubleValue, 0, 'f', 6)
                .arg(text(gps[(NSString *)kCGImagePropertyGPSLatitudeRef]))
                .arg(longitude.doubleValue, 0, 'f', 6)
                .arg(text(gps[(NSString *)kCGImagePropertyGPSLongitudeRef]));
        }
    }
    return result;
}

} // namespace Imaging
