#!/usr/bin/env bash
# Downloads raylib, and the font of the word game, into the vendor folder.
set -euo pipefail

NAME=raylib-5.5_linux_amd64
SHA256=3d95ef03d5b38dfa55c0a16ca122d382134b078f0e5b270b52fe7eae0549c000
URL=https://github.com/raysan5/raylib/releases/download/5.5/$NAME.tar.gz

FONT_SHA256=4361126189a2d0e0da66999352db58aaf1b4ca940faf8a8239d725f8303d890d
FONT_URL=https://raw.githubusercontent.com/google/fonts/d50d12f162efc7bde4ce60f64b03949c56c9f317/ofl/andika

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

curl -fsSL -o "$download/Andika-Bold.ttf" "$FONT_URL/Andika-Bold.ttf"
echo "$FONT_SHA256  $download/Andika-Bold.ttf" | sha256sum --check --quiet
curl -fsSL -o "$download/Andika-OFL.txt" "$FONT_URL/OFL.txt"

mkdir -p vendor
cp -P "$download/$NAME"/lib/libraylib.so* "$download/$NAME/LICENSE" vendor/
cp "$download/Andika-Bold.ttf" "$download/Andika-OFL.txt" vendor/
echo "raylib 5.5 and the font Andika are in $PWD/vendor"
