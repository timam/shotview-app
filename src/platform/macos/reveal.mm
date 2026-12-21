#include "platform/reveal.h"

#import <AppKit/AppKit.h>

void revealInFileManager(const QString &path)
{
    [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:
        @[[NSURL fileURLWithPath:path.toNSString()]]];
}
