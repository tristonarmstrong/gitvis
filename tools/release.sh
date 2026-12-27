#!/bin/sh
# Make the archive of a release for this computer in build/dist. The workflow `release` runs it for each system.
set -eu
cd "$(dirname "$0")/.."
version=$(tools/version.sh)
./build.sh
arch=$(uname -m); [ "$arch" != aarch64 ] || arch=arm64
mkdir -p build/dist
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
if [ "$(uname -s)" = Darwin ]; then
    file=gitvis-$version-macos-$arch.tar.gz
    tools/bundle.sh "$tmp"
    tar -czf "build/dist/$file" -C "$tmp" GitVis.app
else
    file=gitvis-$version-linux-$arch.tar.gz
    mkdir "$tmp/lib"
    cp build/gitvis "$tmp/gitvis"
    cp build/lib/libwgpu_native.so "$tmp/lib/"
    tar -czf "build/dist/$file" -C "$tmp" gitvis lib
fi
echo "Made build/dist/$file"
