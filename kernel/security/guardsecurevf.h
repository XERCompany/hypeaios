#pragma once

#include "hcpp/types.hpp"

namespace hype::security {

    // GuardSecureVF — verification firewall between SecureCore subsystems:
    // boot image trust, GPU firmware-structure trust and protected virtual
    // memory regions. It records violations instead of panicking so firmware
    // without Secure Boot still runs in a clearly marked development mode.
    struct GuardSecureVfStatus {
        hcpp::u32 checks;
        hcpp::u32 passed;
        hcpp::u32 violations;
        bool boot_chain_ok;
        bool gpu_chain_ok;
        bool memory_chain_ok;
    };

    void guardsecurevf_reset() noexcept;
    bool guardsecurevf_check_boot_chain() noexcept;
    bool guardsecurevf_check_gpu_chain() noexcept;
    bool guardsecurevf_check_memory_chain() noexcept;
    const GuardSecureVfStatus& guardsecurevf_status() noexcept;

}  // namespace hype::security
