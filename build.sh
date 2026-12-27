#!/bin/sh
# Build GitVis into build/gitvis. Needs blood 0.0.19 and Clang. Linux also needs the desktop headers (Wayland, xkbcommon, xcb, HarfBuzz, FreeType, Fontconfig, D-Bus).
set -eu
cd "$(dirname "$0")"
WGPU=v29.0.1.1
libdir=pkg/ui/linux/third_party/lib
fail() { echo "build.sh: $*" >&2; exit 1; }
for t in blood clang; do command -v "$t" >/dev/null || fail "install $t"; done

# macOS has the GPU, text and sound libraries in the system.
if [ "$(uname -s)" = Darwin ]; then
    mkdir -p build
    [ -d .blood/pkgs ] || tools/b pkg fetch
    tools/b build gitvis.main -o build/gitvis
    echo "Built build/gitvis"
    exit 0
fi

# The GPU library is a prebuilt file with a fixed checksum. It is the only download.
if [ ! -f "$libdir/libwgpu_native.so" ]; then
    case "$(uname -m)" in
        aarch64) arch=aarch64 sum=015fcdf1dbae82e614a783cc38017e5399ae0927a889fe9b69c9b664bc61b47a ;;
        x86_64) arch=x86_64 sum=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a ;;
        *) fail "there is no build for $(uname -m)" ;;
    esac
    for t in curl unzip sha256sum; do command -v "$t" >/dev/null || fail "install $t"; done
    tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
    curl -fsSL -o "$tmp/w.zip" "https://github.com/gfx-rs/wgpu-native/releases/download/$WGPU/wgpu-linux-$arch-release.zip"
    echo "$sum  $tmp/w.zip" | sha256sum -c - >/dev/null || fail "the download has a wrong checksum"
    mkdir -p "$libdir"; unzip -qo -j "$tmp/w.zip" lib/libwgpu_native.so -d "$libdir"
fi
mkdir -p build/lib
# An open GitVis uses this file. A write into it stops the program, so replace the file only by a move.
if ! cmp -s "$libdir/libwgpu_native.so" build/lib/libwgpu_native.so; then
    cp "$libdir/libwgpu_native.so" build/lib/new.so
    mv -f build/lib/new.so build/lib/libwgpu_native.so
fi
BLOOD_JOBS="${BLOOD_JOBS:-4}" tools/b build gitvis.main -o build/gitvis
echo "Built build/gitvis"
