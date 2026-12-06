#!/bin/sh
# Builds every app in apps/ into dist/<app>.elf with the Xtensa compiler PlatformIO installs.
# Run scripts/fetch-sources.sh first, because the apps include their creators' code from sources/.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin/xtensa-esp32s3-elf-g++}"
mkdir -p dist
for app in apps/*/; do
  name=$(basename "$app")
  # The same flags Espressif's elf_loader uses for shared objects, plus no exceptions or RTTI,
  # because the firmware exports no C++ runtime to apps.
  "$CXX" -Os -std=gnu++17 -mlongcalls -fPIC -shared -nostdlib -nostartfiles \
    -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--strip-all \
    -Isdk -Ikit -Isources -o "dist/$name.elf" "$app"*.cpp -lgcc
  echo "dist/$name.elf"
done
