#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="build/Tab Group Sweep.app"
engine="../../work/engine-mac"
cmake_cmd="${CMAKE_COMMAND:-cmake}"
"$cmake_cmd" -S ../engine -B "$engine" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
"$cmake_cmd" --build "$engine" --parallel 4
"$engine/sweep-store-tests"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$app/Contents/Frameworks"
cp "$engine/libSweepStore.dylib" "$app/Contents/Frameworks/libSweepStore.dylib"
for arch in arm64 x86_64; do
  xcrun swiftc -swift-version 5 -O -target "$arch-apple-macos12.0" -framework AppKit -framework WebKit -L "$engine" -lSweepStore -Xlinker -rpath -Xlinker @executable_path/../Frameworks main.swift -o "build/Sweep-$arch"
done
lipo -create build/Sweep-arm64 build/Sweep-x86_64 -output "$app/Contents/MacOS/TabGroupSweep"
ditto ../shared/ui "$app/Contents/Resources/ui"
cp ../shared/strings.json "$app/Contents/Resources/strings.json"
cp Info.plist "$app/Contents/Info.plist"
cp ../THIRD-PARTY-NOTICES.md "$app/Contents/Resources/THIRD-PARTY-NOTICES.md"
cp "$engine/THIRD-PARTY-LICENSES.txt" "$app/Contents/Resources/Native-Licenses.txt"
if [ -f ../shared/icon.icns ]; then cp ../shared/icon.icns "$app/Contents/Resources/icon.icns"; fi
codesign --force --deep --sign - "$app"
"$app/Contents/MacOS/TabGroupSweep" --self-test
