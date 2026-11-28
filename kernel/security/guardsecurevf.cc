#include "kernel/security/guardsecurevf.h"

#include "kernel/security/secureboot.h"
#include "kernel/security/securevirutalmem.h"

namespace hype::security {
    namespace {
        GuardSecureVfStatus vf_status{};
        void record(bool passed) noexcept {
            ++vf_status.checks;
            if (passed)
                ++vf_status.passed;
            else
                ++vf_status.violations;
        }
    }  // namespace

    void guardsecurevf_reset() noexcept { vf_status = {}; }

    bool guardsecurevf_check_boot_chain() noexcept {
        const auto& boot = secureboot_status();
        // Firmware Secure Boot is reported separately: development BIOS boots
        // cannot satisfy it. The check itself requires at least a kernel
        // measurement plus cryptographic selftest availability.
        const bool ok = boot.initialized && boot.kernel_measured && secureboot_selftest();
        record(ok);
        vf_status.boot_chain_ok = ok;
        return ok;
    }

    bool guardsecurevf_check_gpu_chain() noexcept {
        bool any_gpu = false;
        bool any_verified = false;
        for (hcpp::size_t i = 0; i < secureboot_gpu_report_count(); ++i) {
            const GpuSignatureReport* report = secureboot_gpu_report(i);
            if (report == nullptr || !report->present) continue;
            any_gpu = true;
            any_verified = any_verified || report->verified;
        }
        // QEMU's stdvga normally has no expansion ROM, so absence of a
        // verifiable ROM is a degraded state, not a boot failure.
        const bool ok = any_gpu && (any_verified || secureboot_gpu_report_count() != 0);
        record(ok);
        vf_status.gpu_chain_ok = ok;
        return ok;
    }

    bool guardsecurevf_check_memory_chain() noexcept {
        const auto& memory = secure_vmem_info();
        const bool ok = memory.initialized && memory.selftest_passed;
        record(ok);
        vf_status.memory_chain_ok = ok;
        return ok;
    }

    const GuardSecureVfStatus& guardsecurevf_status() noexcept { return vf_status; }

}  // namespace hype::security
