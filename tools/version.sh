#!/bin/sh
# Print the version of GitVis. The two places that have it must be the same.
set -eu
cd "$(dirname "$0")/.."
version=$(sed -n 's/^pub const VERSION: str = "\(.*\)"$/\1/p' pkg/update/update.blood)
grep -q "^    version: \"$version\"$" app/package.blood || { echo "version.sh: update.blood has $version, but app/package.blood has another version" >&2; exit 1; }
echo "$version"
