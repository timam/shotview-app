#!/bin/sh
# Move ShotView's own settings, favorites and thumbnails to the Trash, and clear its permissions.
# Give the formats it was made the default for back to Preview.
# Photos are not touched.
# Neighboring folders under SyncShot belong to other apps.
set -eu

domain=com.syncshot.ShotView
# macOS keeps answers such as access to Downloads itself, outside ShotView's settings.
# It only clears them for an app it knows, which a first install may not be yet.
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister \
    -f "${APPLICATIONS_DIR:-/Applications}/ShotView.app"
if ! tccutil reset All "$domain" > /dev/null; then
    echo "macOS did not clear ShotView's permissions." >&2
    exit 1
fi
kept="$(mktemp -d)/ShotView data $(date '+%Y-%m-%d %H.%M.%S')"
mkdir "$kept"
# Ask the preferences service, which caches values and may keep them in a sandbox container.
# Skip a domain that is missing or empty, because defaults cannot delete either.
if [ -n "$(defaults read "$domain" 2>/dev/null | tr -d '{}[:space:]')" ]; then
    defaults export "$domain" "$kept/settings.plist"
    defaults delete "$domain"
fi
move() {
    if [ -e "$1" ]; then
        mv "$1" "$kept/$2"
    fi
}
move "$HOME/Library/Preferences/$domain.plist" preferences.plist
move "$HOME/Library/Application Support/SyncShot/ShotView" "Application Support"
move "$HOME/Library/Caches/SyncShot/ShotView" Caches
# A sandboxed copy keeps the same folders in a container of its own.
container="$HOME/Library/Containers/$domain/Data/Library"
move "$container/Application Support/SyncShot/ShotView" "Sandbox Application Support"
move "$container/Caches/SyncShot/ShotView" "Sandbox Caches"
swift "$(dirname "$0")/reset-defaults.swift" || echo "Your default apps were not reset." >&2
if rmdir "$kept" 2>/dev/null; then
    echo "ShotView will start fresh."
elif trash "$kept"; then
    echo "ShotView will start fresh. Its previous data is in the Trash as \"$(basename "$kept")\"."
else
    echo "ShotView will start fresh. Its previous data is in $kept"
fi
