#pragma once

#include "hcpp/types.hpp"
#include "kernel/boot_info.hpp"

namespace hype::security {

    struct SecureCoreInfo {
        bool initialized;
        bool firmware_secure_boot;
        bool uefi_path;
        bool kernel_measured;
        bool kernel_signature_valid;
        hcpp::size_t gpu_devices;
        hcpp::size_t gpu_verified;
        bool secure_vmem_ready;
        hcpp::u32 verification_violations;
        bool selftest_passed;
    };

    bool securecore_initialize(const BootInfo& boot_info) noexcept;
    const SecureCoreInfo& securecore_info() noexcept;
    bool securecore_selftest() noexcept;

}  // namespace hype::security
