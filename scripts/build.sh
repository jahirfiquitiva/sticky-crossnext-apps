#!/bin/sh
# Builds every app in apps/ into dist/<app>.elf with the Xtensa compiler PlatformIO installs.
# Run scripts/fetch-sources.sh first, because the apps include their creators' code from sources/.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin/xtensa-esp32s3-elf-g++}"
mkdir -p dist
for app in apps/*/; do
  name=$(basename "$app")
  # An app whose creator's code is several files lists them in sources.txt, one path under sources/
  # a line, so each is compiled on its own as its creator builds it.
  extra=""
  [ -f "${app}sources.txt" ] && extra=$(sed 's|^|sources/|' "${app}sources.txt")
  # Folders under sources/ that the creator's code includes headers from, one a line.
  [ -f "${app}includes.txt" ] && extra="$extra $(sed 's|^|-Isources/|' "${app}includes.txt")"
  # The same flags Espressif's elf_loader uses for shared objects, plus no exceptions or RTTI,
  # because the firmware exports no C++ runtime to apps. Switches are compiled without lookup
  # tables, because the linker fails an assertion on their relocations in large apps such as
  # Geometry Tutor.
  # shellcheck disable=SC2086 # the extra sources are split on purpose
  "$CXX" -Os -std=gnu++17 -mlongcalls -fno-jump-tables -fno-tree-switch-conversion -fPIC -shared -nostdlib -nostartfiles \
    -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--strip-all \
    -Isdk -Ikit -Isources -o "dist/$name.elf" "$app"*.cpp $extra -lgcc
  echo "dist/$name.elf"
done
