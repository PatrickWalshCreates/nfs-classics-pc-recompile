#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The launcher's app, from this folder and a kit (tools/make_dmg.sh makes one; the installer app holds one):
#   launcher/mac/make_app.sh <kit folder> <install.sh> <version> <out .app>
# Needs Apple's Command Line Tools. Signed ad hoc. No game code or data goes in.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
KIT="$1"; INSTALL="$2"; VERSION="$3"; APP="$4"
NAME="Need for Speed Classics"
[ -f "$KIT/mac/launcher_copy.py" ] && [ -f "$KIT/lib/libpc_runtime.a" ] || { echo "not a complete kit: $KIT"; exit 1; }
TMP="$APP.new"; W="$(mktemp -d)"; trap 'rm -rf "$W" "$TMP"' EXIT
rm -rf "$TMP" && mkdir -p "$TMP/Contents/MacOS" "$TMP/Contents/Resources"
xcrun clang -fobjc-arc -O2 -Wall -arch arm64 -mmacosx-version-min=15.0 -isysroot "$(xcrun --show-sdk-path)" \
  -framework Cocoa -framework WebKit -o "$TMP/Contents/MacOS/launcher" "$HERE/main.m"
cp -R "$KIT" "$TMP/Contents/Resources/kit"
cp -R "$HERE/../ui" "$TMP/Contents/Resources/ui"
cp "$INSTALL" "$TMP/Contents/Resources/install.sh"
echo "$VERSION" > "$TMP/Contents/Resources/kit/VERSION"
mkdir "$W/icon.iconset"
for s in 16 32 128 256 512; do
  sips -z $s $s "$HERE/icon.png" --out "$W/icon.iconset/icon_${s}x${s}.png" >/dev/null
  sips -z $((s * 2)) $((s * 2)) "$HERE/icon.png" --out "$W/icon.iconset/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$W/icon.iconset" -o "$TMP/Contents/Resources/launcher.icns"
cat > "$TMP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleName</key><string>$NAME</string>
  <key>CFBundleDisplayName</key><string>$NAME</string>
  <key>CFBundleIdentifier</key><string>io.github.patrickwalshcreates.nfs-classics.launcher</string>
  <key>CFBundleExecutable</key><string>launcher</string>
  <key>CFBundleIconFile</key><string>launcher</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$VERSION</string>
  <key>CFBundleVersion</key><string>$VERSION</string>
  <key>LSMinimumSystemVersion</key><string>15.0</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.racing-games</string>
  <key>NSPrincipalClass</key><string>NSApplication</string>
  <key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
codesign --force --deep --sign - "$TMP" >/dev/null 2>&1
rm -rf "$APP" && mv "$TMP" "$APP"
echo "app: $APP"
