#!/bin/sh
# Sign a sandboxed build. Without SIGN_IDENTITY, make a local test copy with its own app ID,
# since a sandboxed app takes over the preferences of an installed copy that shares its ID.
set -eu

here=$(dirname "$0")
app=$1
package=$2
plist="$app/Contents/Info.plist"
identity=${SIGN_IDENTITY:--}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$here/ShotView.entitlements" "$work/app.entitlements"

if [ "$identity" = - ]; then
    plutil -replace CFBundleIdentifier -string com.syncshot.ShotView.sandbox "$plist"
else
    : "${TEAM_ID:?Set TEAM_ID to your Apple Developer team ID}"
    : "${PROVISIONING_PROFILE:?Set PROVISIONING_PROFILE to the Mac App Store profile}"
    : "${INSTALLER_IDENTITY:?Set INSTALLER_IDENTITY to the Mac Installer Distribution certificate}"
    cp "$PROVISIONING_PROFILE" "$app/Contents/embedded.provisionprofile"
    xattr -cr "$app"
    /usr/libexec/PlistBuddy \
        -c "Add :com.apple.application-identifier string $TEAM_ID.$(plutil -extract CFBundleIdentifier raw "$plist")" \
        -c "Add :com.apple.developer.team-identifier string $TEAM_ID" "$work/app.entitlements"
fi

# ShotView only uses SQLite. This plugin needs a database client that Macs do not have.
rm -f "$app/Contents/PlugIns/sqldrivers/libqsqlmimer.dylib"

# Qt also ships Intel code, which ShotView does not support. Refuse any library that needs a
# newer macOS than the app promises.
minimum=$(plutil -extract LSMinimumSystemVersion raw "$plist")
find "$app/Contents" -type f \( -perm +111 -o -name '*.dylib' \) > "$work/files"
while IFS= read -r file; do
    case $(lipo -archs "$file" 2>/dev/null) in
        *x86_64*) lipo -thin arm64 "$file" -output "$file" ;;
    esac
    needs=$(otool -l "$file" 2>/dev/null | awk '/minos/ { print $2; exit }')
    if [ -n "$needs" ] && [ "$(printf '%s\n' "$needs" "$minimum" | sort -V | tail -1)" != "$minimum" ]; then
        echo "$(basename "$file") needs macOS $needs, but ShotView promises $minimum" >&2
        exit 1
    fi
done < "$work/files"

# install.sh already signed the bundle locally. Replace each signature from the inside out.
find "$app/Contents/Frameworks" "$app/Contents/PlugIns" "$app/Contents/Resources" \
    -type f -name '*.dylib' -exec codesign --force --sign "$identity" {} +
find "$app/Contents/Frameworks" -maxdepth 1 -name '*.framework' \
    -exec codesign --force --sign "$identity" {} +
codesign --force --sign "$identity" --entitlements "$here/helper.entitlements" \
    "$app/Contents/MacOS/shotview-gpr"
codesign --force --sign "$identity" --entitlements "$work/app.entitlements" "$app"
codesign --verify --deep --strict "$app"

if [ "$identity" = - ]; then
    echo "Signed a sandboxed test copy at $app"
else
    productbuild --component "$app" /Applications --sign "$INSTALLER_IDENTITY" "$package"
    echo "Created $package"
fi
