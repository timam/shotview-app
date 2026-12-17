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
        NSApp.presentationOptions = NSApplicationPresentationAutoHideDock
            | NSApplicationPresentationAutoHideMenuBar;
    } else if (!enabled && previous) {
        NSApp.presentationOptions = *previous;
        previous.reset();
    }
}
