#!/bin/sh
# build.sh — HypeAI OS build entry point.
#
# Usage:
#   ./build.sh            build the kernel image (default)
#   ./build.sh test       build + run the UEFI Secure Boot test chain
#   ./build.sh run        build + boot in QEMU (BIOS path)
#   ./build.sh run-uefi   build + boot in QEMU (UEFI path)
#   ./build.sh iso        build the bootable ISO
#   ./build.sh vdi        build the VirtualBox disk image
#   ./build.sh hxer NAME  regenerate a userland program blob from
#                         kernel/userland/programs/NAME.cc
#   ./build.sh clean      remove all build artifacts
#   ./build.sh deps       install build dependencies (Debian/Ubuntu)
set -e
cd "$(dirname "$0")"

JOBS="$(nproc 2>/dev/null || echo 4)"

case "${1:-all}" in
    all)
        make all -j"$JOBS"
        ;;
    test)
        make all -j"$JOBS"
        make test-uefi-secureboot
        ;;
    run)
        make run
        ;;
    run-uefi)
        make run-uefi
        ;;
    iso)
        make iso
        ;;
    vdi)
        make vdi
        ;;
    hxer)
        [ -n "$2" ] || { echo "usage: ./build.sh hxer NAME" >&2; exit 1; }
        sh tools/build_hxer_program.sh "$2"
        ;;
    clean)
        make clean
        ;;
    deps)
        sudo apt-get update
        sudo apt-get install -y build-essential clang lld nasm mtools \
            xorriso qemu-system-x86 ovmf python3 efitools sbsigntool
        echo "dependencies installed"
        ;;
    *)
        echo "unknown target: $1" >&2
        sed -n '2,16p' "$0" >&2
        exit 1
        ;;
esac
