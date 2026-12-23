#!/bin/sh
# Build "build/7th Legion.app" with SDL3 inside. The game data is not
# included: the app finds or asks for the installation at launch.
set -eu
cd "$(dirname "$0")/.."
[ "$(uname)" = Darwin ] || { echo "The app bundle needs macOS" >&2; exit 1; }
cmake -S . -B build -DLEGION_SDL3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
app="build/7th Legion.app"
exe="$app/Contents/MacOS/legion"
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Frameworks"
cp build/legion "$exe"
sdl=$(otool -L "$exe" | awk '/libSDL3/ { print $1; exit }')
case "$sdl" in
/*) ;;
*) echo "Expected an absolute SDL3 library path, got '$sdl'" >&2; exit 1 ;;
esac
cp -L "$sdl" "$app/Contents/Frameworks/libSDL3.0.dylib"
chmod u+w "$app/Contents/Frameworks/libSDL3.0.dylib"
install_name_tool -id @rpath/libSDL3.0.dylib "$app/Contents/Frameworks/libSDL3.0.dylib"
install_name_tool -change "$sdl" @executable_path/../Frameworks/libSDL3.0.dylib "$exe"
# Take the icon from the installation, if there is one.
icon=
if data=$(build/legion --find-data 2>/dev/null); then
    program=$(find "$data" -maxdepth 1 -iname legion.exe | head -n 1)
    mkdir -p "$app/Contents/Resources"
    python3 scripts/app_icon.py "$program" "$app/Contents/Resources/legion.icns"
    icon="<key>CFBundleIconFile</key><string>legion</string>"
else
    echo "No installation found, so the app keeps the generic icon" >&2
fi
minimum=$(otool -l "$exe" | awk '$1 == "minos" { print $2; exit }')
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>7th Legion</string>
    <key>CFBundleDisplayName</key><string>7th Legion</string>
    <key>CFBundleIdentifier</key><string>local.7thlegion.port</string>
    <key>CFBundleExecutable</key><string>legion</string>
    $icon
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>1.00</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>LSMinimumSystemVersion</key><string>$minimum</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.strategy-games</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
# An ad hoc signature is enough to run on the Mac that built it.
codesign --force --sign - "$app/Contents/Frameworks/libSDL3.0.dylib"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
echo "Built $app"
