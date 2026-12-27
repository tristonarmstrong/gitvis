#!/bin/sh
# Install GitVis for this user: ./install.sh. Remove it: ./install.sh --remove
# It writes only below $PREFIX (default ~/.local), and on macOS also $APPS/GitVis.app (default ~/Applications). It does not need sudo.
set -eu
cd "$(dirname "$0")"
prefix=${PREFIX:-$HOME/.local}
app=$prefix/lib/gitvis
desktop=$prefix/share/applications/gitvis.desktop
icon=$prefix/share/icons/hicolor/scalable/apps/gitvis.svg
mac=${APPS:-$HOME/Applications}/GitVis.app

if [ "${1:-}" = "--remove" ]; then
    if [ "$(uname -s)" = Darwin ]; then
        rm -rf "$mac"
        rm -f "$prefix/bin/gitvis"
        echo "Removed GitVis."
        exit 0
    fi
    rm -f "$prefix/bin/gitvis" "$desktop" "$icon" "$app/gitvis" "$app/lib/libwgpu_native.so"
    rmdir "$app/lib" "$app" 2>/dev/null || true
    echo "Removed GitVis."
    exit 0
fi

./build.sh
if [ "$(uname -s)" = Darwin ]; then
    for t in rsvg-convert iconutil codesign; do command -v "$t" >/dev/null || { echo "install.sh: install $t" >&2; exit 1; }; done
    tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
    new=$tmp/GitVis.app; icons=$tmp/gitvis.iconset
    mkdir -p "$new/Contents/MacOS" "$new/Contents/Resources" "$icons" "$prefix/bin" "$(dirname "$mac")"
    cp build/gitvis "$new/Contents/MacOS/gitvis"
    for s in 16 32 128 256 512; do
        rsvg-convert -w $s -h $s data/gitvis.svg -o "$icons/icon_${s}x$s.png"
        rsvg-convert -w $((s * 2)) -h $((s * 2)) data/gitvis.svg -o "$icons/icon_${s}x$s@2x.png"
    done
    iconutil -c icns "$icons" -o "$new/Contents/Resources/gitvis.icns"
    # An app that Finder starts does not get the PATH of the shell, so the folder of `gh` goes into the app.
    gh=$(command -v gh || true)
    cp data/Info.plist "$new/Contents/Info.plist"
    plutil -replace LSEnvironment.GITVIS_PATH -string "${gh:+$(dirname "$gh")}" "$new/Contents/Info.plist"
    codesign --force --sign - "$new"
    rm -rf "$mac"
    mv "$new" "$mac"
    ln -sf "$mac/Contents/MacOS/gitvis" "$prefix/bin/gitvis"
    echo "Installed $mac and $prefix/bin/gitvis"
    exit 0
fi
# A new file and a move, so that an open GitVis continues to run.
put() { install -Dm755 "build/$1" "$app/$1.new"; mv -f "$app/$1.new" "$app/$1"; }
put lib/libwgpu_native.so
put gitvis
mkdir -p "$prefix/bin" "$(dirname "$desktop")"
ln -sf "$app/gitvis" "$prefix/bin/gitvis"
install -Dm644 data/gitvis.svg "$icon"
sed "s|^Exec=gitvis|Exec=\"$prefix/bin/gitvis\"|" data/gitvis.desktop > "$desktop"
echo "Installed $prefix/bin/gitvis"
case ":$PATH:" in *":$prefix/bin:"*) ;; *) echo "Add $prefix/bin to your PATH." ;; esac
