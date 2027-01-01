#include "platform/macos/hdr.h"

#include <QGuiApplication>
#include <QQuickWindow>
#include <QScreen>

#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>

bool showsHdr(const QScreen *screen)
{
    const auto *native = screen ? screen->nativeInterface<QNativeInterface::QCocoaScreen>() : nullptr;
    return native && native->nativeScreen().maximumPotentialExtendedDynamicRangeColorComponentValue > 1;
}

void allowHdr()
{
    for (const auto *screen : QGuiApplication::screens()) {
        if (showsHdr(screen))
            qputenv("QSG_RHI_HDR", "scrgb");
    }
}

void prepareHdr(QQuickWindow &window, std::function<bool()> brightPhoto)
{
    CAMetalLayer *metal = nil;
    CALayer *root = reinterpret_cast<NSView *>(window.winId()).layer;
    for (CALayer *layer in [@[root] arrayByAddingObjectsFromArray:root.sublayers ?: @[]]) {
        if ([layer isKindOfClass:CAMetalLayer.class])
            metal = static_cast<CAMetalLayer *>(layer);
    }
    if (!metal)
        return;
    static const auto space = CGColorSpaceCreateWithName(kCGColorSpaceExtendedDisplayP3);
    QObject::connect(&window, &QQuickWindow::beforeRendering, &window,
                     [metal, brightPhoto = std::move(brightPhoto)] {
                         // Qt sets both again whenever it resizes the window.
                         if (metal.pixelFormat != MTLPixelFormatRGBA16Float)
                             return;
                         // Qt means linear sRGB, but ShotView draws with Display P3's own numbers.
                         if (!metal.colorspace || !CFEqual(metal.colorspace, space))
                             metal.colorspace = space;
                         const bool bright = brightPhoto();
                         if (metal.wantsExtendedDynamicRangeContent != bright)
                             metal.wantsExtendedDynamicRangeContent = bright;
                     }, Qt::DirectConnection);
}
