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
    if (enabled) {
        // Clear the desktop, but reveal the Dock and menus when the pointer reaches their edges.
        // Arriving from a full-screen Space, macOS leaves the Dock out until this is set again.
        const auto apply = ^{
            NSApp.presentationOptions = NSApplicationPresentationDefault;
            NSApp.presentationOptions = NSApplicationPresentationAutoHideDock
                | NSApplicationPresentationAutoHideMenuBar;
        };
        if (!previous) {
            previous = NSApp.presentationOptions;
            spaceObserver = [center addObserverForName:NSWorkspaceActiveSpaceDidChangeNotification
                                                object:nil
                                                 queue:NSOperationQueue.mainQueue
                                            usingBlock:^(NSNotification *) {
                // In the background this would bring ShotView back in front.
                if (NSApp.active)
                    apply();
            }];
        }
        apply();
    } else if (previous) {
        [center removeObserver:spaceObserver];
        spaceObserver = nil;
        NSApp.presentationOptions = *previous;
        previous.reset();
    }
}
