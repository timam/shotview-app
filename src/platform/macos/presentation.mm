#include "platform/motion.h"

#import <AppKit/AppKit.h>

#include <optional>

bool reducedMotion()
{
    return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}

void setDesktopPresentation(bool enabled)
{
    static std::optional<NSApplicationPresentationOptions> previous;
    static id spaceObserver = nil;
    auto *center = NSWorkspace.sharedWorkspace.notificationCenter;
    if (enabled && !previous) {
        previous = NSApp.presentationOptions;
        // Clear the desktop, but reveal the Dock and menus when the pointer reaches their edges.
        constexpr auto options = NSApplicationPresentationAutoHideDock
            | NSApplicationPresentationAutoHideMenuBar;
        NSApp.presentationOptions = options;
        // Arriving from a full-screen Space, macOS leaves the Dock out until this is set again.
        spaceObserver = [center addObserverForName:NSWorkspaceActiveSpaceDidChangeNotification
                                            object:nil
                                             queue:NSOperationQueue.mainQueue
                                        usingBlock:^(NSNotification *) {
            NSApp.presentationOptions = NSApplicationPresentationDefault;
            NSApp.presentationOptions = options;
        }];
    } else if (!enabled && previous) {
        [center removeObserver:spaceObserver];
        spaceObserver = nil;
        NSApp.presentationOptions = *previous;
        previous.reset();
    }
}
