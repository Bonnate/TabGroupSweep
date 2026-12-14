#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="build/Tab Group Sweep.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
for arch in arm64 x86_64; do
  xcrun swiftc -swift-version 5 -O -target "$arch-apple-macos12.0" -framework AppKit -framework ApplicationServices -framework WebKit ChromeMenu.swift main.swift -o "build/Sweep-$arch"
done
lipo -create build/Sweep-arm64 build/Sweep-x86_64 -output "$app/Contents/MacOS/TabGroupSweep"
ditto ../shared/ui "$app/Contents/Resources/ui"
cp ../shared/strings.json "$app/Contents/Resources/strings.json"
cp Info.plist "$app/Contents/Info.plist"
cp ../THIRD-PARTY-NOTICES.md "$app/Contents/Resources/THIRD-PARTY-NOTICES.md"
if [ -f ../shared/icon.icns ]; then cp ../shared/icon.icns "$app/Contents/Resources/icon.icns"; fi
codesign --force --deep --sign - "$app"
"$app/Contents/MacOS/TabGroupSweep" --self-test
