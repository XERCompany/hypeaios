#!/bin/sh
# install.sh — install HypeAI OS build dependencies.
#
# Covers Debian/Ubuntu (apt) directly and prints exact package hints for
# Fedora/Arch/macOS. Verifies every required tool afterwards and fixes
# the common lld/lld-link discovery problem: distro packages often ship
# only versioned binaries (ld.lld-18, lld-link-18) without the generic
# symlinks the build looks up.
set -e
cd "$(dirname "$0")"

log() { printf 'install: %s\n' "$*"; }

if command -v apt-get >/dev/null 2>&1; then
    log "apt detected — installing packages"
    sudo apt-get update
    sudo apt-get install -y \
        build-essential clang lld llvm nasm mtools xorriso \
        qemu-system-x86 websockify novnc ovmf python3 efitools sbsigntool zip
else
    log "apt not found — install these packages manually:"
    echo "  Fedora: clang lld llvm nasm mtools xorriso qemu-system-x86 edk2-ovmf python3"
    echo "  Arch:   clang lld llvm nasm mtools xorriso qemu-system-x86 edk2-ovmf python"
    echo "  macOS:  brew install llvm nasm mtools xorriso qemu"
fi

# --- lld discovery fix -------------------------------------------------
# `ld` in the Makefile is GNU ld, but the UEFI path needs lld-link and
# the flat userland link uses ld.lld. Distro packages frequently expose
# only versioned names; create generic symlinks where missing.
fix_link() {
    name="$1"; shift
    command -v "$name" >/dev/null 2>&1 && return 0
    for candidate in "$@"; do
        if command -v "$candidate" >/dev/null 2>&1; then
            target="$(command -v "$candidate")"
            log "linking $name -> $target"
            sudo ln -sf "$target" "/usr/local/bin/$name"
            return 0
        fi
    done
    return 1
}

missing=0
fix_link lld-link lld-link-20 lld-link-19 lld-link-18 lld-link-17 lld-link-16 lld-link-15 lld-link-14 || missing=1
fix_link ld.lld ld.lld-20 ld.lld-19 ld.lld-18 ld.lld-17 ld.lld-16 ld.lld-15 ld.lld-14 || missing=1

# llvm lib dirs sometimes hide the binaries entirely
if ! command -v lld-link >/dev/null 2>&1; then
    for d in /usr/lib/llvm-*/bin /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin; do
        if [ -x "$d/lld-link" ]; then
            log "linking lld-link from $d"
            sudo ln -sf "$d/lld-link" /usr/local/bin/lld-link
            sudo ln -sf "$d/ld.lld" /usr/local/bin/ld.lld 2>/dev/null || true
            missing=0
            break
        fi
    done
fi

# --- verification ------------------------------------------------------
log "verifying toolchain"
fail=0
for tool in clang clang++ ld nasm python3 mformat xorriso qemu-system-x86_64; do
    if command -v "$tool" >/dev/null 2>&1; then
        printf '  ok      %s\n' "$tool"
    else
        printf '  MISSING %s\n' "$tool"
        fail=1
    fi
done
for tool in lld-link ld.lld; do
    if command -v "$tool" >/dev/null 2>&1; then
        printf '  ok      %s\n' "$tool"
    else
        printf '  MISSING %s (see lld notes above)\n' "$tool"
        fail=1
    fi
done

if [ "$fail" -eq 0 ] && [ "$missing" -eq 0 ]; then
    log "all build dependencies present — run ./build.sh"
else
    log "some dependencies are missing — see the list above"
    exit 1
fi
