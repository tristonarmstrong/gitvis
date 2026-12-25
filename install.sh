#!/bin/sh
# Install GitVis for this user: ./install.sh. Remove it: ./install.sh --remove
# It writes only below $PREFIX (default ~/.local). It does not need sudo.
set -eu
cd "$(dirname "$0")"
prefix=${PREFIX:-$HOME/.local}
app=$prefix/lib/gitvis
desktop=$prefix/share/applications/gitvis.desktop
icon=$prefix/share/icons/hicolor/scalable/apps/gitvis.svg

if [ "${1:-}" = "--remove" ]; then
    rm -f "$prefix/bin/gitvis" "$desktop" "$icon" "$app/gitvis" "$app/lib/libwgpu_native.so"
    rmdir "$app/lib" "$app" 2>/dev/null || true
    echo "Removed GitVis."
    exit 0
fi

./build.sh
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
