#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
mkdir -p build

code="${OVMF_SECUREBOOT_CODE:-/usr/share/OVMF/OVMF_CODE_4M.snakeoil.fd}"
vars_template="${OVMF_SECUREBOOT_VARS:-/usr/share/OVMF/OVMF_VARS_4M.snakeoil.fd}"
vars=build/OVMF_VARS_SECUREBOOT_TEST.fd
log=build/test-uefi-secureboot.log

if [[ ! -f "$code" || ! -f "$vars_template" ]]; then
  echo "OVMF snakeoil Secure Boot firmware not found" >&2
  exit 1
fi
cp "$vars_template" "$vars"

# The snakeoil OVMF variables have Secure Boot enabled and trust the snakeoil
# development certificate used by the Makefile's signing step. A successful
# hand-off therefore proves both firmware enforcement and HypeAI's internal
# kernel-signature verification.
timeout 16 qemu-system-x86_64 \
  -cpu qemu64,+smep,+smap \
  -machine q35 \
  -drive if=pflash,format=raw,readonly=on,file="$code" \
  -drive if=pflash,format=raw,file="$vars" \
  -drive format=raw,file=build/hypeai-os.img \
  -serial stdio -display none -no-reboot >"$log" 2>&1 || true

cat "$log"
grep -q "HypeBoot-UEFI: kernel loaded, signature=verified" "$log"
grep -q "securecore bootfw=secureboot kernel=signed" "$log"
grep -q "svmem=ready" "$log"
grep -q "HYPEAI OS BOOT OK - HypeAICode++ x86_64 long mode" "$log"
grep -q "runtime boot=yes" "$log"
echo "UEFI Secure Boot signed-loader and signed-kernel test passed"
