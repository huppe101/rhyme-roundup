#!/bin/sh
# Packs the built game into dist/Rhyme Roundup.app (run via `make app`).
set -eu
cd "$(dirname "$0")/.."

APP="dist/Rhyme Roundup.app"
ICONSET="dist/AppIcon.iconset"

rm -rf "$APP" "$ICONSET"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$ICONSET"

cp rhyme "$APP/Contents/MacOS/rhyme"
cp packaging/Info.plist "$APP/Contents/Info.plist"

# app icon: every size macOS asks for, from the 1024px master
for size in 16 32 128 256 512; do
    sips -z $size $size assets/icon.png --out "$ICONSET/icon_${size}x${size}.png" >/dev/null
    double=$((size * 2))
    sips -z $double $double assets/icon.png --out "$ICONSET/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/AppIcon.icns"
rm -rf "$ICONSET"

# any loose asset files travel in Resources (the game itself embeds its models and shader)
cp assets/icon.png "$APP/Contents/Resources/icon.png"

codesign --force --sign - "$APP" >/dev/null 2>&1 || echo "warning: ad-hoc codesign failed"

echo "Built $APP"
echo "Linked libraries (only macOS system ones should appear):"
otool -L "$APP/Contents/MacOS/rhyme" | tail -n +2
if otool -L "$APP/Contents/MacOS/rhyme" | tail -n +2 | grep -vqE '^\s*(/System/Library/|/usr/lib/)'; then
    echo "error: the binary depends on a non-system dynamic library" >&2
    exit 1
fi
