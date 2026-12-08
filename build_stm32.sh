#! /bin/bash
# Build the STM32L4S5 firmware into build/.
# build/ is wiped first if it holds an ESP or host build (CMake can't switch
# compilers in place), or when called as "./build_stm32.sh clean".
set -e

if [ "$1" == "clean" ] || ! grep -q "^STM32:BOOL=ON" build/CMakeCache.txt 2>/dev/null; then
    rm -rf build
fi

cmake -S . -B build -G Ninja -DSTM32=ON
cmake --build build

echo "Firmware: build/ignition_control_unit.elf"
