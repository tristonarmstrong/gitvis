#!/bin/sh
# Test a real update on this computer: an installed copy, a local server, and a release with the version 99.0.0.
# It writes only into a temporary folder. The first build of the test release takes the most time.
set -eu
cd "$(dirname "$0")/.."
root=$(pwd); version=$(tools/version.sh)
tmp=$(mktemp -d); server=
trap '[ -z "$server" ] || { kill "$server"; wait "$server" 2>/dev/null || true; }; rm -rf "$tmp"' EXIT
tools/release.sh
mkdir -p "$tmp/src" "$tmp/www/latest/download" "$tmp/www/download/v99.0.0"
tar -cf - --exclude ./.git --exclude ./build --exclude ./docs --exclude ./marketing . | tar -xf - -C "$tmp/src"
for f in pkg/update/update.blood app/package.blood; do
    sed "s/\"$version\"/\"99.0.0\"/" "$f" > "$tmp/src/$f"
done
(cd "$tmp/src" && tools/release.sh)
new=$(basename "$tmp"/src/build/dist/*.tar.gz)
old=$(echo "$new" | sed "s/99.0.0/$version/")
if [ "$(uname -s)" = Darwin ]; then app=$tmp/apps; run=$app/GitVis.app/Contents/MacOS/gitvis; else app=$tmp/lib/gitvis; run=$app/gitvis; fi
mkdir -p "$app"
tar -xzf "$root/build/dist/$old" -C "$app"
python3 -I -m http.server 8931 --bind 127.0.0.1 -d "$tmp/www" >/dev/null 2>&1 & server=$!
sleep 1
export GITVIS_UPDATE_URL=http://127.0.0.1:8931
file=$tmp/www/download/v99.0.0/$new
sums() { echo "$(shasum -a 256 "$file" | cut -d' ' -f1)  $new" > "$tmp/www/latest/download/SHA256SUMS"; }
# try NAME WORDS VERSION: the update must say WORDS, and the installed version must then be VERSION.
try() {
    said=$("$run" --update 2>&1) || true
    now=$("$run" --version)
    case "$said" in *"$2"*) ;; *) echo "FAILED $1: $said" >&2; exit 1 ;; esac
    [ "$now" = "gitvis $3" ] || { echo "FAILED $1: the version is $now" >&2; exit 1; }
    [ "$(ls -A "$(dirname "$app")" | grep -c gitvis-update)" = 0 ] && [ "$(ls -A "$app" | grep -c gitvis-update)" = 0 ] || { echo "FAILED $1: files stay" >&2; exit 1; }
    echo "ok $1"
}
try "no release" "404" "$version"
# The shell finds the program through PATH and a link, as after install.sh.
mkdir "$tmp/path"; ln -s "$run" "$tmp/path/gitvis"
full=$run; PATH=$tmp/path:$PATH; run=gitvis
try "a start through PATH" "404" "$version"
cp "$tmp/src/build/dist/$new" "$file"; sums; echo x >> "$file"
try "a changed file" "wrong checksum" "$version"
mkdir "$tmp/bad"; tar -xzf "$tmp/src/build/dist/$new" -C "$tmp/bad"
printf '#!/bin/sh\nexit 1\n' > "$(find "$tmp/bad" -name gitvis -type f)"
tar -czf "$file" -C "$tmp/bad" $(ls "$tmp/bad"); sums
try "a release that does not start" "does not start" "$version"
cp "$tmp/src/build/dist/$new" "$file"; sums
try "a good release" "Installed gitvis 99.0.0" 99.0.0
run=$full
try "the same release again" "newest version" 99.0.0
[ "$(uname -s)" != Darwin ] || codesign -v "$app/GitVis.app"
