#!/bin/sh
# Make GitVis.app from build/gitvis: tools/bundle.sh FOLDER. Only for macOS.
# data/gitvis.icns comes from data/gitvis.svg (rsvg-convert, then iconutil).
set -eu
cd "$(dirname "$0")/.."
app=$1/GitVis.app
version=$(tools/version.sh)
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp build/gitvis "$app/Contents/MacOS/gitvis"
cp data/gitvis.icns "$app/Contents/Resources/gitvis.icns"
cp data/Info.plist "$app/Contents/Info.plist"
plutil -replace CFBundleShortVersionString -string "$version" "$app/Contents/Info.plist"
plutil -replace CFBundleVersion -string "$version" "$app/Contents/Info.plist"
# An app that Finder starts does not get the PATH of the shell, so the folder of `gh` goes into the app.
plutil -replace LSEnvironment.GITVIS_PATH -string "${GITVIS_PATH:-}" "$app/Contents/Info.plist"
codesign --force --sign - "$app" 2>/dev/null
