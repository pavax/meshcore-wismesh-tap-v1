#!/usr/bin/env bash
# Builds the firmware into out/. Needs PlatformIO.
set -euo pipefail
cd "$(dirname "$0")/.."

env=tap_touch_ble

command -v pio >/dev/null || { echo "PlatformIO is missing: pip install platformio" >&2; exit 1; }

git submodule sync --quiet
git submodule update --init
scripts/check-submodule.sh

# PlatformIO reports success even if the UF2 step fails, so never reuse an old file
rm -f "external/MeshCore/.pio/build/$env/firmware.uf2"

(
  cd external/MeshCore
  pio run -c ../../envs/tap-touch.ini -e "$env"
  pio run -c ../../envs/tap-touch.ini -e "$env" -t create_uf2
)

mkdir -p out
for ext in zip uf2; do
  cp "external/MeshCore/.pio/build/$env/firmware.$ext" "out/$env.$ext"
done
echo "Done: out/$env.zip and out/$env.uf2"
