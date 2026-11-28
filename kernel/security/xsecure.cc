#include "kernel/security/xsecure.h"

namespace hype::security {

    void secure_zero(void* data, hcpp::size_t bytes) noexcept {
        auto* out = static_cast<volatile hcpp::u8*>(data);
        while (bytes-- != 0) *out++ = 0;
    }

    bool secure_equal32(const hcpp::u8 left[32], const hcpp::u8 right[32]) noexcept {
        hcpp::u8 diff = 0;
        for (hcpp::u8 i = 0; i < 32; ++i) diff |= static_cast<hcpp::u8>(left[i] ^ right[i]);
        return diff == 0;
    }

    bool secure_equal64(const hcpp::u8 left[64], const hcpp::u8 right[64]) noexcept {
        hcpp::u8 diff = 0;
        for (hcpp::u8 i = 0; i < 64; ++i) diff |= static_cast<hcpp::u8>(left[i] ^ right[i]);
        return diff == 0;
    }

    hcpp::u8 bootinfo_secure_flags(const BootInfo& boot_info) noexcept {
        return boot_info.reserved1[bootinfo_secure_flags_index];
    }

    ImageTrust bootinfo_kernel_trust(const BootInfo& boot_info) noexcept {
        return static_cast<ImageTrust>(boot_info.reserved1[bootinfo_kernel_trust_index]);
    }

    void bootinfo_set_secure_flags(BootInfo& boot_info, hcpp::u8 flags) noexcept {
        boot_info.reserved1[bootinfo_secure_flags_index] = flags;
    }

    void bootinfo_set_kernel_trust(BootInfo& boot_info, ImageTrust trust) noexcept {
        boot_info.reserved1[bootinfo_kernel_trust_index] = static_cast<hcpp::u8>(trust);
    }

}  // namespace hype::security
