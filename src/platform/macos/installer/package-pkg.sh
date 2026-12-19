#!/bin/sh
# Build a local test package from a deployed VShot bundle.
set -eu
payload=$1
output=$2
test "$(plutil -extract CFBundleIdentifier raw "$payload/Contents/Info.plist")" = com.syncshot.VShot
version=$(plutil -extract CFBundleShortVersionString raw "$payload/Contents/Info.plist")
codesign --verify --deep --strict "$payload"

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir "$stage/payload"
ditto "$payload" "$stage/payload/VShot.app"
# Treat the viewer and its bundled frameworks as one replaceable app.
cat > "$stage/components.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<array>
    <dict>
        <key>RootRelativeBundlePath</key><string>VShot.app</string>
        <key>BundleIsRelocatable</key><false/>
        <key>BundleIsVersionChecked</key><true/>
        <key>BundleHasStrictIdentifier</key><true/>
        <key>BundleOverwriteAction</key><string>upgrade</string>
    </dict>
</array>
</plist>
PLIST

pkgbuild --root "$stage/payload" --component-plist "$stage/components.plist" \
    --identifier com.syncshot.VShot.pkg --version "$version" \
    --install-location /Applications "$stage/VShot.pkg"
mv -f "$stage/VShot.pkg" "$output"
