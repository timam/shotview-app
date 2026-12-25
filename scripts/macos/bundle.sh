#!/bin/sh
# Put together a signed ShotView.app in APPLICATIONS_DIR. Every Mac package starts here.
# Register supported formats through Info.plist. Leave defaults to the user.
# With SANDBOX=1, the app runs under the same limits as the App Store version.
set -eu

destination=${APPLICATIONS_DIR:-/Applications}
target="$destination/ShotView.app"
bundle_id() {
    plutil -extract CFBundleIdentifier raw "$1/Contents/Info.plist"
}

check_target() {
    if [ -L "$target" ] || { [ -e "$target" ] && [ "$(bundle_id "$target")" != com.syncshot.ShotView ]; }; then
        echo "Cannot replace an unrelated app or symlink at $target" >&2
        exit 1
    fi
}

check_target
stage=$(mktemp -d "$destination/.shotview-install.XXXXXXXX")
app="$stage/ShotView.app"
cleanup() {
    if [ -d "$stage/previous.app" ] && [ ! -e "$target" ]; then
        mv "$stage/previous.app" "$target" || return
    fi
    rm -rf "$stage"
}
trap cleanup EXIT
# The deploy tool runs otool thousands of times. Skipping Xcode's wrapper makes it several times faster.
otool=$(xcrun -f otool)
echo "Packaging ShotView. This takes about a minute..."
if ! PATH="$(dirname "$otool"):$PATH" cmake --install "${BUILD_DIR:-build/release}" --prefix "$stage" > "$stage/package.log" 2>&1; then
    tail -20 "$stage/package.log" >&2
    exit 1
fi
test "$(bundle_id "$app")" = com.syncshot.ShotView
test "$(plutil -extract CFBundleDocumentTypes.0.CFBundleTypeRole raw "$app/Contents/Info.plist")" = Viewer
test "$(plutil -extract CFBundleDocumentTypes.0.LSHandlerRank raw "$app/Contents/Info.plist")" = Alternate
printf '[Paths]\nPrefix = .\nPlugins = PlugIns\nQmlImports = Resources/qml\n' > "$app/Contents/Resources/qt.conf"
codesign --force --deep --sign - --timestamp=none "$app"
if [ "${SANDBOX:-}" = 1 ]; then
    rules="$(dirname "$0")/appstore"
    codesign --force --sign - --entitlements "$rules/helper.entitlements" "$app/Contents/MacOS/shotview-gpr"
    codesign --force --sign - --entitlements "$rules/ShotView.entitlements" "$app"
fi
codesign --verify --deep --strict "$app"

check_target
if [ -d "$target" ]; then
    mv "$target" "$stage/previous.app"
fi
mv "$app" "$target"
echo "Installed $target. No changes requested to default viewers."
