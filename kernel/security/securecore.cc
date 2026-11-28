#include "kernel/security/securecore.h"

#include "kernel/security/guardsecurevf.h"
#include "kernel/security/secureboot.h"
#include "kernel/security/securevirutalmem.h"
#include "kernel/serial.hpp"

namespace hype::security {
    namespace {
        SecureCoreInfo core_info{};
    }  // namespace

    bool securecore_initialize(const BootInfo& boot_info) noexcept {
        core_info = {};
        secureboot_initialize(boot_info);
        secure_vmem_initialize();
        guardsecurevf_reset();

        core_info.selftest_passed = secure_vmem_selftest() && secureboot_selftest();
        const bool boot_ok = guardsecurevf_check_boot_chain();
        const bool gpu_ok = guardsecurevf_check_gpu_chain();
        const bool memory_ok = guardsecurevf_check_memory_chain();

        hcpp::size_t verified = 0;
        for (hcpp::size_t i = 0; i < secureboot_gpu_report_count(); ++i) {
            const GpuSignatureReport* report = secureboot_gpu_report(i);
            if (report != nullptr && report->verified) ++verified;
        }

        const auto& boot = secureboot_status();
        core_info.initialized = true;
        core_info.firmware_secure_boot = boot.firmware_secure_boot;
        core_info.uefi_path = boot.uefi_path;
        core_info.kernel_measured = boot.kernel_measured;
        core_info.kernel_signature_valid = boot.kernel_signature_valid;
        core_info.gpu_devices = secureboot_gpu_report_count();
        core_info.gpu_verified = verified;
        core_info.secure_vmem_ready = secure_vmem_info().initialized;
        core_info.verification_violations = guardsecurevf_status().violations;

        serial::write("securecore bootfw=");
        serial::write(core_info.firmware_secure_boot ? "secureboot"
                                                     : (core_info.uefi_path ? "uefi-open" : "legacy-bios"));
        serial::write(" kernel=");
        serial::write(core_info.kernel_signature_valid ? "signed" : "measured");
        serial::write(" gpu=");
        serial::write_dec32(static_cast<hcpp::u32>(core_info.gpu_verified));
        serial::write("/");
        serial::write_dec32(static_cast<hcpp::u32>(core_info.gpu_devices));
        serial::write(" svmem=");
        serial::write_line(core_info.secure_vmem_ready ? "ready" : "off");

        return boot_ok && gpu_ok && memory_ok && core_info.selftest_passed;
    }

    const SecureCoreInfo& securecore_info() noexcept { return core_info; }

    bool securecore_selftest() noexcept { return core_info.selftest_passed; }

}  // namespace hype::security
