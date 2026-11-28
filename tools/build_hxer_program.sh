#!/bin/sh
# build_hxer_program.sh <name> - regenerate kernel/userland/<name>.cc blob
# from kernel/userland/programs/<name>.cc using the shared entry shim.
set -e
cd "$(dirname "$0")/.."
NAME="$1"
WORK="build/$NAME"
mkdir -p "$WORK"
clang++ -target x86_64-unknown-none -std=c++17 -ffreestanding -fno-builtin \
    -fno-exceptions -fno-rtti -fno-pic -mcmodel=large -mno-red-zone \
    -nostdinc -fno-use-cxa-atexit -fno-threadsafe-statics -O2 -I . \
    -c "kernel/userland/programs/$NAME.cc" -o "$WORK/prog.o"
nasm -f elf64 kernel/userland/programs/hxercpp_shim.asm -o "$WORK/shim.o"
ld -o "$WORK/$NAME.bin" --oformat binary \
    -T kernel/userland/programs/hxercpp_link.ld "$WORK/shim.o" "$WORK/prog.o"
python3 tools/build_hxer_blob.py "$WORK/$NAME.bin" "kernel/userland/$NAME.cc" "$NAME"
echo "$NAME blob regenerated"
