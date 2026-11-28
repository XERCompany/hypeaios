# SecureCore and UEFI Secure Boot

HypeAI OS now has a layered SecureCore implementation:

- `kernel/security/secureboot.h/.cc` — kernel-image measurement, ECDSA-P256/SHA-256 image verification API, PCI GPU expansion-ROM structure verification (`0x55AA` + `PCIR` + checksum + vendor/device identity).
- `kernel/security/securevirutalmem.h/.cc` — secure virtual-memory region tracker with ownership, sealing and access validation over the kernel VMM.
- `kernel/security/xsecure.h` — shared SecureCore constants, BootInfo trust bytes and the signed-image trailer layout.
- `kernel/security/guardsecurevf.h` — verification firewall status/bridge for boot, GPU and memory checks.
- `kernel/security/securecore.h/.cc` — runtime orchestration and serial trust report.

## Kernel image signatures

`tools/sign_kernel.py` appends a 208-byte `HYPESIG1` trailer to `kernel.bin`.
The UEFI loader verifies:

1. trailer magic/version/algorithm;
2. payload size;
3. pinned development P-256 public key;
4. SHA-256 payload digest;
5. ECDSA-P256 signature.

Invalid or missing kernel signatures are fatal on the UEFI path. The BIOS path
loads the same signed kernel but currently only measures it because the legacy
BIOS chain has no firmware trust anchor.

## UEFI Secure Boot

When the snakeoil development key and `sbsign` are available, the build signs
`BOOTX64.EFI` as `BOOTX64-signed.EFI`; `tools/mkimage.py` places that signed
loader in the ESP. The QEMU snakeoil firmware chain can be tested with:

```sh
make test-uefi-secureboot
```

Expected serial markers:

```text
HypeBoot-UEFI: kernel loaded, signature=verified
securecore bootfw=secureboot kernel=signed gpu=0/1 svmem=ready
```

The bundled key is the public OVMF snakeoil development chain. It proves the
full mechanism in QEMU, but it is not production key material. For a physical
Secure Boot machine, either enroll `build/uefi/secureboot-dev-cert.pem` in the
firmware trust database or re-sign `BOOTX64.EFI` with a private key already
trusted by that machine. Production HypeAI images should replace both the
snakeoil UEFI key and the deterministic kernel development key with offline
key material.

## GPU verification boundary

SecureCore verifies PCI expansion-ROM structure and identity when a GPU exposes
an option ROM. Many virtual GPUs (including QEMU stdvga) expose no ROM, so
`gpu=0/1` means one GPU was found but no verifiable ROM exists. Cryptographic
vendor firmware signatures need GPU/vendor-specific firmware interfaces and are
a later native-driver milestone.
