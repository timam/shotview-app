#include <QByteArray>
#include <QColorSpace>
#include <QImage>
#include <QString>
#include <QtEnvironmentVariables>

#import <CoreImage/CoreImage.h>
#import <ImageIO/ImageIO.h>

namespace Imaging {
namespace {

// Draws the target-sized corner of the photo. Null on any error, which render:toBitmap: can't report.
QImage renderCoreImage(CIImage *photo, QSize target, bool bright)
{
    if (qEnvironmentVariableIsSet("SHOTVIEW_PROCESSOR"))
        return {};
    // One context serves every decode thread.
    // Without the limit, developing 100 megapixels takes over 4 GB, and longer.
    static CIContext *context =
        [[CIContext contextWithOptions:@{kCIContextCacheIntermediates: @NO,
                                         kCIContextMemoryLimit: @512}] retain];
    static const auto sdrSpace = CGColorSpaceCreateWithName(kCGColorSpaceDisplayP3);
    static const auto hdrSpace = CGColorSpaceCreateWithName(kCGColorSpaceExtendedDisplayP3);

    QImage result(target, bright ? QImage::Format_RGBA16FPx4_Premultiplied
                                 : photo.opaque ? QImage::Format_RGBX8888
                                                : QImage::Format_RGBA8888_Premultiplied);
    if (result.isNull())
        return {};
    CIRenderDestination *destination =
        [[CIRenderDestination alloc] initWithBitmapData:result.bits()
                                                  width:target.width()
                                                 height:target.height()
                                            bytesPerRow:result.bytesPerLine()
                                                 format:bright ? kCIFormatRGBAh : kCIFormatRGBA8];
    destination.colorSpace = bright ? hdrSpace : sdrSpace;
    NSError *error = nil;
    CIRenderTask *task = [context startTaskToRender:photo toDestination:destination error:&error];
    const bool drawn = task && [task waitUntilCompletedAndReturnError:&error];
    [destination release];
    if (!drawn)
        return {};
    result.setColorSpace(QColorSpace::DisplayP3);
    return result;
}

// Empty when there is no picture or it has too many pixels.
QSize pixelSize(CIImage *photo)
{
    if (!photo || CGRectIsInfinite(photo.extent))
        return {};
    const QSize size(qRound(photo.extent.size.width), qRound(photo.extent.size.height));
    return qint64(size.width()) * size.height() > 128'000'000 ? QSize() : size;
}

QSize fittedSize(QSize size, QSize bounds)
{
    return bounds.isEmpty() ? size
        : size.boundedTo(size.scaled(bounds, Qt::KeepAspectRatio)).expandedTo({1, 1});
}

// Scales the photo to fit the bounds, then draws it. The caller provides the autorelease pool.
QImage fitCoreImage(CIImage *photo, QSize bounds, QSize *originalSize, bool bright)
{
    const auto size = pixelSize(photo);
    if (size.isEmpty())
        return {};
    const auto target = fittedSize(size, bounds);
    if (bright) {
        // A MacBook at full brightness still shows light three times above white. Ease anything
        // brighter down to that, so clouds keep their shape. Midtones stay as they are.
        photo = [photo imageByApplyingFilter:@"CIToneMapHeadroom"
                         withInputParameters:@{@"inputTargetHeadroom": @3}];
    }
    if (target != size) {
        // Repeat the outer pixels, or scaling would mix them with the nothing around the photo.
        const auto scale = CGAffineTransformMakeScale(double(target.width()) / size.width(),
                                                      double(target.height()) / size.height());
        photo = [[photo imageByClampingToExtent] imageByApplyingTransform:scale
                                                    highQualityDownsample:YES];
    }
    const QImage result = renderCoreImage(photo, target, bright);
    if (result.isNull())
        return {};
    if (originalSize)
        *originalSize = size;
    return result;
}

} // namespace

// Decode, scale and convert on the graphics chip. Null when Core Image can't read the file.
QImage decodeCoreImage(const QString &path, QSize bounds, QSize *originalSize, bool hdr)
{
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
        CIImage *photo = nil;
        // shortcut: HDR needs macOS 15, where a photo says how bright it gets; older ones show SDR.
        if (@available(macOS 15.0, *)) {
            if (hdr) {
                photo = [CIImage imageWithContentsOfURL:url
                                                options:@{kCIImageApplyOrientationProperty: @YES,
                                                          kCIImageExpandToHDR: @YES}];
                if (photo.contentHeadroom <= 1)
                    photo = nil;
            }
        }
        const bool bright = photo;
        if (!bright) {
            photo = [CIImage imageWithContentsOfURL:url
                                            options:@{kCIImageApplyOrientationProperty: @YES,
                                                      kCIImageToneMapHDRtoSDR: @YES}];
        }
        return fitCoreImage(photo, bounds, originalSize, bright);
    }
}

// The JPEG inside a RAW. The caller turns it, because the RAW says how.
QImage decodeCoreImage(const QByteArray &jpeg, QSize bounds)
{
    @autoreleasepool {
        CIImage *photo = [CIImage imageWithData:jpeg.toNSData()
                                        options:@{kCIImageToneMapHDRtoSDR: @YES}];
        return fitCoreImage(photo, bounds, nullptr, false);
    }
}

// Develops a RAW on the graphics chip. Null when Apple doesn't support the camera.
QImage developCoreImage(const QString &path, QSize bounds, QSize *originalSize)
{
    @autoreleasepool {
        CIRAWFilter *raw = [CIRAWFilter filterWithImageURL:[NSURL fileURLWithPath:path.toNSString()]];
        // The filter also opens a JPEG that is only named like a RAW. That has no decoder version.
        if (!raw.decoderVersion)
            return {};
        const auto size = pixelSize(raw.outputImage);
        if (size.isEmpty())
            return {};
        const auto target = fittedSize(size, bounds);
        // The other side may end in part of a pixel, which Apple mixes with black. The target
        // rounds down, so that row or column isn't drawn.
        raw.scaleFactor = qMax(double(target.width()) / size.width(),
                               double(target.height()) / size.height());
        const QImage result = renderCoreImage(raw.outputImage, target, false);
        if (!result.isNull() && originalSize)
            *originalSize = size;
        return result;
    }
}

} // namespace Imaging
