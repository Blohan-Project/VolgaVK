#!/bin/bash
set -eu
cd "$(dirname "$0")"
clang-21 --target=aarch64-linux-android31 -Oz -fPIC -ffreestanding -fno-stack-protector -ffunction-sections -c profile.c -o profile.o
lld -flavor gnu -T profile.ld profile.o -o profile.elf
llvm-objcopy -O binary --only-section=.code profile.elf profile.bin
python3 package_exp.py "$1"
python3 test_arm.py
