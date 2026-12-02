#!/bin/sh
# Build the release packages into dist/. Usage: tools/package.sh <version, e.g. v0.1.0>
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VER=${1:?version, e.g. v0.1.0}
DIST=$ROOT/dist
NAME=RetroKeyboardTester-$VER-win7-10
rm -rf "$DIST/$NAME" "$DIST/$NAME.zip"
mkdir -p "$DIST/$NAME"
make -C "$ROOT/win7" clean >/dev/null
make -C "$ROOT/win7"
cp "$ROOT/win7/build/RKT7.exe" "$DIST/$NAME/"
mkdir -p "$DIST/$NAME/layouts"
for f in "$ROOT"/layouts/*.txt; do sed 's/$/\r/' "$f" > "$DIST/$NAME/layouts/$(basename "$f")"; done
# plain text readme with CRLF for Windows
sed "s/@VERSION@/$VER/" "$ROOT/tools/LIESMICH.txt" | sed 's/$/\r/' > "$DIST/$NAME/LIESMICH.txt"
(cd "$DIST" && rm -f "$NAME.zip" && zip -q -r -9 "$NAME.zip" "$NAME")
(cd "$DIST" && sha256sum "$NAME.zip" > "$NAME.zip.sha256")
ls -la "$DIST"
