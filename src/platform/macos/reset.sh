#!/bin/sh
# Move ShotView's own settings, favorites and thumbnails to the Trash. Photos are not touched.
# Neighboring folders under SyncShot belong to other apps.
set -eu

domain=com.syncshot.ShotView
kept="$(mktemp -d)/ShotView data $(date '+%Y-%m-%d %H.%M.%S')"
mkdir "$kept"
# Ask the preferences service, which caches values and may keep them in a sandbox container.
if defaults read "$domain" >/dev/null 2>&1; then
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
if rmdir "$kept" 2>/dev/null; then
    echo "ShotView will start fresh."
elif trash "$kept"; then
    echo "ShotView will start fresh. Its previous data is in the Trash as \"$(basename "$kept")\"."
else
    echo "ShotView will start fresh. Its previous data is in $kept"
fi
