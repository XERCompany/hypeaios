#pragma once

#include "hcpp/types.hpp"

namespace hype::x86 {

    // CPU security-feature activation for the HypeAI kernel. Enables what
    // the silicon offers, best-effort per feature:
    //   EFER.NXE  — page-table XD bit enforcement (vmm_noexec mappings)
    //   CR4.SMEP  — ring0 cannot execute user pages (when ring3 arrives)
    //   CR4.SMAP  — ring0 cannot read/write user pages without the
    //               explicit usercopy gate (stac/clac, future wave)
    //   CR0.WP    — supervisor honours read-only pages in ring0
    // The boot page tables stay executable so enabling NXE cannot break
    // the running kernel; it only makes the XD bit in new mappings live.
    struct HardeningInfo {
        bool nxe;
        bool smep;
        bool smap;
        bool cr0_wp;
    };

    void hardening_initialize() noexcept;
    const HardeningInfo& hardening_info() noexcept;

}  // namespace hype::x86
