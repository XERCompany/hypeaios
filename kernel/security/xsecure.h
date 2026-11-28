#pragma once

#include "hcpp/types.hpp"
#include "kernel/boot_info.hpp"

namespace hype::security {

    // BootInfo.reserved1 transport layout shared by BIOS stage2, the UEFI
    // loader and the kernel SecureCore. Byte 0 is firmware/boot-path state,
    // byte 1 is kernel-image trust, byte 2 is GPU trust, byte 3 is secure
    // virtual-memory state, bytes 4..7 are a short measurement marker.
    constexpr hcpp::size_t bootinfo_secure_flags_index = 0;
    constexpr hcpp::size_t bootinfo_kernel_trust_index = 1;
    constexpr hcpp::size_t bootinfo_gpu_trust_index = 2;
    constexpr hcpp::size_t bootinfo_vmem_trust_index = 3;
    constexpr hcpp::size_t bootinfo_measurement_index = 4;

    constexpr hcpp::u8 secure_flag_firmware_secure_boot = 1u << 0;
    constexpr hcpp::u8 secure_flag_setup_mode = 1u << 1;
    constexpr hcpp::u8 secure_flag_custom_mode = 1u << 2;
    constexpr hcpp::u8 secure_flag_uefi_path = 1u << 3;

    enum class ImageTrust : hcpp::u8 {
        Unknown = 0,
        Unsigned = 1,
        Invalid = 2,
        HashMeasured = 3,
        SignatureVerified = 4,
    };

    constexpr hcpp::u64 secure_image_magic = 0x3147495345595048ull;  // "HYPESIG1"
    constexpr hcpp::u32 secure_image_version = 1;
    constexpr hcpp::u32 secure_image_ecdsa_p256_sha256 = 1;

    // Signature trailer appended to KERNEL.BIN by tools/sign_kernel.py.
    // All integer fields are little-endian on the x86_64 target. The ECDSA
    // public key, R and S values use the same 32-byte big-endian limb format
    // as hcpp/ecdsa.hpp.
    struct SecureImageTrailer {
        hcpp::u64 magic;
        hcpp::u32 version;
        hcpp::u32 algorithm;
        hcpp::u64 payload_size;
        hcpp::u8 payload_hash[32];
        hcpp::u8 public_key[64];
        hcpp::u8 signature_r[32];
        hcpp::u8 signature_s[32];
        hcpp::u8 key_id[16];
        hcpp::u32 flags;
        hcpp::u32 reserved;
    } __attribute__((packed));

    static_assert(sizeof(SecureImageTrailer) == 208);

    // Development trust root. The matching private key is scalar 1 in
    // tools/sign_kernel.py, so this is suitable only for deterministic OS
    // development builds. Production images must replace/enroll a private
    // root key outside the public repository.
    inline constexpr hcpp::u8 secure_dev_public_key[64] = {
        0x6b, 0x17, 0xd1, 0xf2, 0xe1, 0x2c, 0x42, 0x47, 0xf8, 0xbc, 0xe6, 0xe5, 0x63, 0xa4, 0x40, 0xf2,
        0x77, 0x03, 0x7d, 0x81, 0x2d, 0xeb, 0x33, 0xa0, 0xf4, 0xa1, 0x39, 0x45, 0xd8, 0x98, 0xc2, 0x96,
        0x4f, 0xe3, 0x42, 0xe2, 0xfe, 0x1a, 0x7f, 0x9b, 0x8e, 0xe7, 0xeb, 0x4a, 0x7c, 0x0f, 0x9e, 0x16,
        0x2b, 0xce, 0x33, 0x57, 0x6b, 0x31, 0x5e, 0xce, 0xcb, 0xb6, 0x40, 0x68, 0x37, 0xbf, 0x51, 0xf5,
    };

    void secure_zero(void* data, hcpp::size_t bytes) noexcept;
    bool secure_equal32(const hcpp::u8 left[32], const hcpp::u8 right[32]) noexcept;
    bool secure_equal64(const hcpp::u8 left[64], const hcpp::u8 right[64]) noexcept;
    hcpp::u8 bootinfo_secure_flags(const BootInfo& boot_info) noexcept;
    ImageTrust bootinfo_kernel_trust(const BootInfo& boot_info) noexcept;
    void bootinfo_set_secure_flags(BootInfo& boot_info, hcpp::u8 flags) noexcept;
    void bootinfo_set_kernel_trust(BootInfo& boot_info, ImageTrust trust) noexcept;

}  // namespace hype::security
