#!/bin/sh
# Quit ShotView as ⌘Q does, so it can finish saving. Never force it.
set -eu

running() {
    pgrep -f '/ShotView.app/Contents/MacOS/ShotVie[w]'
}
pids=$(running) || exit 0
echo "Closing ShotView."
for pid in $pids; do
    osascript -l JavaScript -e "ObjC.import('AppKit');
        const app = $.NSRunningApplication.runningApplicationWithProcessIdentifier($pid);
        if (!app.isNil()) app.terminate;" > /dev/null
done
for _ in 1 2 3 4 5 6 7 8 9 10; do
    running > /dev/null || exit 0
    sleep 1
done
echo "ShotView is still open. Quit it, then try again." >&2
exit 1
