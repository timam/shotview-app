#include "platform/share.h"

#include <QGuiApplication>
#include <QWindow>

#import <AppKit/AppKit.h>

void shareFile(const QString &path, QWindow *window, const QRectF &anchor)
{
    // Only a Cocoa window has an NSView to anchor the menu to.
    if (!window || path.isEmpty() || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return;
    auto *view = reinterpret_cast<NSView *>(window->winId());
    auto *picker = [[[NSSharingServicePicker alloc]
        initWithItems:@[[NSURL fileURLWithPath:path.toNSString()]]] autorelease];
    // Qt's views are flipped, so the anchor's y already runs downward like the window's.
    [picker showRelativeToRect:anchor.toCGRect() ofView:view preferredEdge:NSRectEdgeMaxY];
}
