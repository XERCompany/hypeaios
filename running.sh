#!/bin/sh
# running.sh — boot HypeAI OS in QEMU.
#
# Usage:
#   ./running.sh          BIOS boot, serial console on the terminal
#   ./running.sh uefi     UEFI boot through OVMF
#   ./running.sh display  BIOS boot with a graphical window (GTK)
#   ./running.sh test     build + run the UEFI Secure Boot test chain
#
# The image is built first when missing or older than the sources.
set -e

# Audio backend: none (default, silent), wav (records build/hdaout.wav),
# pa/alsa (host sound). Override: HYPE_AUDIO_BACKEND=wav ./running.sh
case "${HYPE_AUDIO_BACKEND:-none}" in
  wav)  AUDIO_ARGS="-audiodev wav,id=snd0,path=build/hdaout.wav" ;;
  pa)   AUDIO_ARGS="-audiodev pa,id=snd0" ;;
  alsa) AUDIO_ARGS="-audiodev alsa,id=snd0" ;;
  *)    AUDIO_ARGS="-audiodev none,id=snd0" ;;
esac
cd "$(dirname "$0")"

# KVM acceleration when available: without it qemu falls back to pure
# emulation (TCG), which makes a 1080p software-rendered desktop crawl
# and starves input handling. On hosts without /dev/kvm we silently
# keep the emulation fallback.
KVM_ARG=""
if [ -w /dev/kvm ]; then
    KVM_ARG="-enable-kvm"
fi

IMG=build/hypeai-os.img

if [ ! -f "$IMG" ]; then
    echo "running: building the image first"
fi
./build.sh all >/dev/null

MODE="${1:-bios}"

# OVMF firmware lookup across distro package layouts.
find_ovmf() {
    for f in \
        /usr/share/OVMF/OVMF_CODE.fd \
        /usr/share/OVMF/OVMF_CODE_4M.fd \
        /usr/share/ovmf/OVMF.fd \
        /usr/share/edk2/ovmf/OVMF_CODE.fd \
        /usr/share/qemu/OVMF.fd; do
        [ -f "$f" ] && { echo "$f"; return 0; }
    done
    return 1
}

case "$MODE" in
    bios)
        qemu-system-x86_64 $KVM_ARG -drive format=raw,file="$IMG" \
            -device intel-hda -device hda-duplex,audiodev=snd0 -netdev user,id=net0 -device virtio-net-pci,netdev=net0 $AUDIO_ARGS \
            -device sb16,audiodev=snd0 -device adlib,audiodev=snd0 \
            -device AC97,audiodev=snd0 \
            -device ES1370,audiodev=snd0 \
            -serial stdio -display none -no-reboot
        ;;
    uefi)
        OVMF_FW="$(find_ovmf)" || {
            echo "running: OVMF firmware not found - run ./install.sh first" >&2
            exit 1
        }
        qemu-system-x86_64 $KVM_ARG -drive if=pflash,format=raw,readonly=on,file="$OVMF_FW" \
            -drive format=raw,file="$IMG" \
            -serial stdio -display none -no-reboot
        ;;
    display)
        qemu-system-x86_64 $KVM_ARG -drive format=raw,file="$IMG" \
            -device intel-hda -device hda-duplex,audiodev=snd0 -netdev user,id=net0 -device virtio-net-pci,netdev=net0 $AUDIO_ARGS \
            -serial stdio -no-reboot
        ;;
    test)
        ./build.sh test
        ;;
    *)
        echo "usage: ./running.sh [bios|uefi|display|test]" >&2
        exit 1
        ;;
esac
