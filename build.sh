#!/bin/bash

cmake --preset $1
cmake --build --preset $1
arm-none-eabi-objcopy -O binary build/$1/xchord.elf build/fw_$1.bin
