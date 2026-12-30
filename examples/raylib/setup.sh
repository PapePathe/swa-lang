#!/usr/bin/env bash
# Downloads raylib into the vendor folder.
set -euo pipefail

NAME=raylib-5.5_linux_amd64
SHA256=3d95ef03d5b38dfa55c0a16ca122d382134b078f0e5b270b52fe7eae0549c000
URL=https://github.com/raysan5/raylib/releases/download/5.5/$NAME.tar.gz

if [[ "$(uname -s)-$(uname -m)" != "Linux-x86_64" ]]; then
  echo "setup.sh only knows raylib for Linux on x86_64" >&2
  exit 1
fi

cd "$(dirname "$0")"
download=$(mktemp -d)
trap 'rm -rf "$download"' EXIT

curl -fsSL -o "$download/raylib.tar.gz" "$URL"
echo "$SHA256  $download/raylib.tar.gz" | sha256sum --check --quiet
tar -xzf "$download/raylib.tar.gz" -C "$download"

mkdir -p vendor
cp -P "$download/$NAME"/lib/libraylib.so* "$download/$NAME/LICENSE" vendor/
echo "raylib 5.5 is in $PWD/vendor"
