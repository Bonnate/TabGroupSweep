#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../shared"
mkdir -p app.iconset
for n in 16 32 128 256 512; do
  sips -z "$n" "$n" icon-1024.png --out "app.iconset/icon_${n}x${n}.png" >/dev/null
  d=$((n*2))
  sips -z "$d" "$d" icon-1024.png --out "app.iconset/icon_${n}x${n}@2x.png" >/dev/null
done
iconutil -c icns app.iconset -o icon.icns
