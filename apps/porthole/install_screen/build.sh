#!/usr/bin/env bash
# Builds install_screen.bin, or with --check proves that the committed file is what these sources give.
# Uses the toolchain and headers PlatformIO installed for the firmware, so build the firmware once before.
set -euo pipefail
cd "$(dirname "$0")"
packages=${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages
gcc=$packages/toolchain-xtensa-esp-elf/bin/xtensa-esp32s3-elf
sdk=$packages/framework-arduinoespressif32-libs/esp32s3
out=$(mktemp -d); trap 'rm -r "$out"' EXIT
read -ra includes <<< "$(sed 's/-iwithprefixbefore /-isystem/g; s#-isystem#&'"$sdk"'/include/#g' "$sdk/flags/includes")"
"$gcc-g++" -std=gnu++2b -Os -Wall -Wextra -Werror -ffreestanding -fno-exceptions -fno-rtti -fno-jump-tables \
  -fno-tree-switch-conversion -fno-threadsafe-statics -ffunction-sections -mlongcalls -DNDEBUG -DESP_PLATFORM -D__DECLARE_CORE=0 \
  -I. -I.. -I"$sdk/qio_opi/include" "${includes[@]}" -c screen.cpp -o "$out/screen.o"
rom=()
for part in "" .api .libgcc .newlib; do rom+=(-T "$sdk/ld/esp32s3.rom$part.ld"); done
"$gcc-g++" -nostdlib -Wl,--fatal-warnings -Wl,-e,showInstall -T screen.ld "${rom[@]}" -T "$sdk/ld/esp32s3.peripherals.ld" \
  -Wl,-Map="$out/map" "$out/screen.o" "$sdk/lib/libsoc.a" -o "$out/screen.elf"
"$gcc-objcopy" -O binary "$out/screen.elf" "$out/install_screen.bin"
if [ "${1:-}" = --check ]; then
  cmp "$out/install_screen.bin" install_screen.bin || { echo "install_screen.bin is stale: run install_screen/build.sh" >&2; exit 1; }
else
  cp "$out/install_screen.bin" install_screen.bin
  "$gcc-size" -A "$out/screen.elf"
fi
