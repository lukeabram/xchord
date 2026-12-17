#!/bin/bash
set -euo pipefail

preset="$1"
cmake --preset "$preset"
cmake --build --preset "$preset"

# Use the objcopy from the toolchain CMake found, so this works even when the
# toolchain is not on PATH (CMake caches the compiler's full path; a bare
# arm-none-eabi-objcopy would not be found and the .bin would go stale).
toolchain_bin="$(dirname "$(sed -n 's/^CMAKE_AR:FILEPATH=//p' "build/$preset/CMakeCache.txt")")"
objcopy="$toolchain_bin/arm-none-eabi-objcopy"
[ -x "$objcopy" ] || objcopy="arm-none-eabi-objcopy"

"$objcopy" -O binary "build/$preset/xchord.elf" "build/fw_$preset.bin"
echo "Wrote build/fw_$preset.bin"
