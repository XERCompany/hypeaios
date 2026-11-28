#!/bin/sh
# build_hxercpp.sh - regenerate kernel/userland/hxercpp.cc blob.
#
# Compiles the hcpp userland program freestanding, links it flat at the
# kernel user-code base, patches the HXER image-size field and emits the
# embedded byte array. Requires clang++ (any recent version), nasm, ld.
set -e
cd "$(dirname "$0")/.."
WORK=build/hxercpp
mkdir -p "$WORK"
BASE=0x0000020000000000
clang++ -target x86_64-unknown-none -std=c++17 -ffreestanding -fno-builtin \
    -fno-exceptions -fno-rtti -fno-pic -mcmodel=large -mno-red-zone \
    -nostdinc -fno-use-cxa-atexit -fno-threadsafe-statics -O2 -I . \
    -c kernel/userland/programs/hxercpp.cc -o "$WORK/prog.o"
nasm -f elf64 kernel/userland/programs/hxercpp_shim.asm -o "$WORK/shim.o"
ld -o "$WORK/hxercpp.bin" --oformat binary \
    -T kernel/userland/programs/hxercpp_link.ld "$WORK/shim.o" "$WORK/prog.o"
python3 tools/build_hxercpp_blob.py "$WORK/hxercpp.bin" kernel/userland/hxercpp.cc
echo "hxercpp blob regenerated"
