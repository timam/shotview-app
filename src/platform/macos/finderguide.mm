#include "platform/macos/finderguide.h"

#import <AppKit/AppKit.h>

#include <QGuiApplication>

namespace {
NSString *const finderId = @"com.apple.finder";
}

FinderGuide::FinderGuide(QObject *parent, bool observe)
    : QObject(parent)
{
    m_poll.setInterval(200);
    connect(&m_poll, &QTimer::timeout, this, [this] { update(); });
    // Long enough for the click that brings ShotView back to still meet the guide.
    m_leave.setInterval(250);
    m_leave.setSingleShot(true);
    connect(&m_leave, &QTimer::timeout, this, [this] { update(); });
    // A Dock that was to come back while another app was in front does so only now.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            readReserved();
    });
    if (!observe)
        return;
    m_observer = [NSWorkspace.sharedWorkspace.notificationCenter
        addObserverForName:NSWorkspaceDidActivateApplicationNotification
                    object:nil
                     queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *note) {
                    NSRunningApplication *app = note.userInfo[NSWorkspaceApplicationKey];
                    finderInFront([app.bundleIdentifier isEqual:finderId]);
                }];
    m_screenObserver = [NSNotificationCenter.defaultCenter
        addObserverForName:NSApplicationDidChangeScreenParametersNotification
                    object:nil
                     queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *) { readReserved(); }];
    // Finder in front now has just started ShotView, so only later switches to it count.
}

FinderGuide::~FinderGuide()
{
    if (m_observer)
        [NSWorkspace.sharedWorkspace.notificationCenter removeObserver:static_cast<id>(m_observer)];
    if (m_screenObserver)
        [NSNotificationCenter.defaultCenter removeObserver:static_cast<id>(m_screenObserver)];
}

QRect FinderGuide::freeArea(const QRect &viewer, const QMargins &reserved, const QList<QRect> &windows)
{
    const QRect free = viewer.marginsRemoved(reserved);
    QRect taken;
    // shortcut: windows are united into one box, subtract them one by one if scattered windows leave no room
    for (const auto &window : windows) {
        if (window.intersects(free))
            taken |= window;
    }
    QList<QRect> strips{free};
    if (!taken.isNull()) {
        strips = {
            {free.x(), taken.bottom() + 1, free.width(), free.bottom() - taken.bottom()},
            {free.x(), free.y(), free.width(), taken.y() - free.y()},
            {taken.right() + 1, free.y(), free.right() - taken.right(), free.height()},
            {free.x(), free.y(), taken.x() - free.x(), free.height()},
        };
    }
    QRect best;
    qint64 size = 0;
    for (const auto &strip : strips) {
        const QRect room = strip.marginsRemoved({24, 24, 24, 24});
        const auto roomSize = qint64(room.width()) * room.height();
        if (room.width() >= 320 && room.height() >= 120 && roomSize > size) {
            best = room;
            size = roomSize;
        }
    }
    return best.isNull() ? best : best.translated(-viewer.topLeft());
}

void FinderGuide::setWatching(bool watching)
{
    if (watching == m_watching)
        return;
    m_watching = watching;
    if (watching)
        readReserved();
    else
        m_leave.stop();
    update(true);
}

void FinderGuide::setViewer(const QRect &viewer)
{
    if (viewer == m_viewer)
        return;
    m_viewer = viewer;
    readReserved();
    update(true);
}

void FinderGuide::readReserved()
{
    QMetaObject::invokeMethod(this, [this] {
        if (dockHidden())
            return;
        const auto margins = reserved();
        if (!margins || *margins == m_reserved)
            return;
        m_reserved = *margins;
        update(true);
    }, Qt::QueuedConnection);
}

void FinderGuide::finderInFront(bool front)
{
    if (front)
        m_leave.stop();
    else if (m_front && m_guiding)
        m_leave.start();
    m_front = front;
    update();
}

void FinderGuide::update(bool notify)
{
    const bool guiding = m_watching && (m_front || m_leave.isActive());
    const QRect area = guiding ? freeArea(m_viewer, m_reserved, finderWindows()) : QRect();
    if (!guiding)
        m_poll.stop();
    else if (!m_poll.isActive())
        m_poll.start();
    notify = notify || guiding != m_guiding || area != m_area;
    m_guiding = guiding;
    m_area = area;
    if (notify)
        emit changed();
}

// Bounds need no Screen Recording permission. Window titles would, and are never read.
QList<QRect> FinderGuide::finderWindows() const
{
    QList<QRect> windows;
    @autoreleasepool {
        NSRunningApplication *finder =
            [NSRunningApplication runningApplicationsWithBundleIdentifier:finderId].firstObject;
        if (!finder)
            return windows;
        NSArray *list = [static_cast<NSArray *>(CGWindowListCopyWindowInfo(
            kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID))
            autorelease];
        for (NSDictionary *window in list) {
            if ([window[static_cast<NSString *>(kCGWindowOwnerPID)] intValue] != finder.processIdentifier
                || [window[static_cast<NSString *>(kCGWindowLayer)] intValue] != 0)
                continue;
            CGRect bounds;
            const auto dictionary = static_cast<CFDictionaryRef>(
                window[static_cast<NSString *>(kCGWindowBounds)]);
            if (dictionary && CGRectMakeWithDictionaryRepresentation(dictionary, &bounds))
                windows.append(QRectF(bounds.origin.x, bounds.origin.y, bounds.size.width,
                                      bounds.size.height).toAlignedRect());
        }
    }
    return windows;
}

bool FinderGuide::dockHidden() const
{
    return NSApp.presentationOptions & NSApplicationPresentationAutoHideDock;
}

std::optional<QMargins> FinderGuide::reserved() const
{
    @autoreleasepool {
        // Cocoa counts upwards from the bottom of the main display, Qt downwards from its top.
        const NSPoint center = NSMakePoint(m_viewer.center().x(),
            NSMaxY(NSScreen.screens.firstObject.frame) - m_viewer.center().y());
        for (NSScreen *screen in NSScreen.screens) {
            const NSRect frame = screen.frame;
            if (!NSPointInRect(center, frame))
                continue;
            const NSRect visible = screen.visibleFrame;
            return QMarginsF(NSMinX(visible) - NSMinX(frame), NSMaxY(frame) - NSMaxY(visible),
                             NSMaxX(frame) - NSMaxX(visible), NSMinY(visible) - NSMinY(frame))
                .toMargins();
        }
    }
    return std::nullopt;
}
