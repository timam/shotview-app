#include <QColorSpace>
#include <QImage>
#include <QString>

#import <CoreImage/CoreImage.h>
#import <ImageIO/ImageIO.h>

namespace Imaging {

// Decode, scale and convert on the graphics chip. Null when Core Image can't read the file.
QImage decodeCoreImage(const QString &path, QSize bounds, QSize *originalSize, bool hdr)
{
    @autoreleasepool {
        // One context serves every decode thread.
        static CIContext *context =
            [[CIContext contextWithOptions:@{kCIContextCacheIntermediates: @NO}] retain];
        static const auto sdrSpace = CGColorSpaceCreateWithName(kCGColorSpaceDisplayP3);
        static const auto hdrSpace = CGColorSpaceCreateWithName(kCGColorSpaceExtendedDisplayP3);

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
        if (!photo || CGRectIsInfinite(photo.extent))
            return {};
        const QSize size(qRound(photo.extent.size.width), qRound(photo.extent.size.height));
        if (size.isEmpty() || qint64(size.width()) * size.height() > 128'000'000)
            return {};
        const auto target = bounds.isEmpty() ? size
            : size.boundedTo(size.scaled(bounds, Qt::KeepAspectRatio)).expandedTo({1, 1});
        const bool opaque = photo.opaque;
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
        QImage result(target, bright ? QImage::Format_RGBA16FPx4_Premultiplied
                                     : opaque ? QImage::Format_RGBX8888
                                              : QImage::Format_RGBA8888_Premultiplied);
        if (result.isNull())
            return {};
        [context render:photo
               toBitmap:result.bits()
               rowBytes:result.bytesPerLine()
                 bounds:CGRectMake(0, 0, target.width(), target.height())
                 format:bright ? kCIFormatRGBAh : kCIFormatRGBA8
             colorSpace:bright ? hdrSpace : sdrSpace];
        result.setColorSpace(QColorSpace::DisplayP3);
        if (originalSize)
            *originalSize = size;
        return result;
    }
}

} // namespace Imaging
