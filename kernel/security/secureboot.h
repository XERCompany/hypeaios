#pragma once

#include "hcpp/types.hpp"
#include "kernel/boot_info.hpp"
#include "kernel/security/xsecure.h"

namespace hype::security {

    struct SecureBootStatus {
        bool initialized;
        bool uefi_path;
        bool firmware_secure_boot;
        bool setup_mode;
        bool kernel_measured;
        bool kernel_signed;
        bool kernel_signature_valid;
        ImageTrust kernel_trust;
        hcpp::u8 kernel_measurement_prefix[8];
    };

    struct GpuSignatureReport {
        bool present;
        bool rom_present;
        bool header_signature_valid;
        bool pcir_signature_valid;
        bool checksum_valid;
        bool identity_match;
        bool trusted_vendor;
        bool verified;
        hcpp::u16 vendor_id;
        hcpp::u16 device_id;
        hcpp::u32 rom_base;
    };

    void secureboot_initialize(const BootInfo& boot_info) noexcept;
    const SecureBootStatus& secureboot_status() noexcept;
    bool secureboot_verify_signed_image(const void* image, hcpp::size_t image_size) noexcept;
    bool secureboot_measure_kernel(const BootInfo& boot_info) noexcept;
    hcpp::size_t secureboot_scan_gpu_signatures() noexcept;
    hcpp::size_t secureboot_gpu_report_count() noexcept;
    const GpuSignatureReport* secureboot_gpu_report(hcpp::size_t index) noexcept;
    bool secureboot_selftest() noexcept;

}  // namespace hype::security
