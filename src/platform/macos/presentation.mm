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
    if (enabled && !previous) {
        previous = NSApp.presentationOptions;
        // Keep the bottom edge free for the filmstrip and reveal menus at the top.
        NSApp.presentationOptions = NSApplicationPresentationHideDock
            | NSApplicationPresentationAutoHideMenuBar;
    } else if (!enabled && previous) {
        NSApp.presentationOptions = *previous;
        previous.reset();
    }
}
