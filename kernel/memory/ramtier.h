#pragma once

#include "hcpp/types.hpp"

namespace hype::memory {

    // RAM-adaptive operation (user directive: the OS must adapt itself to
    // machines carrying anywhere from 8 to 128 GB). One tier struct is
    // published kernel-wide after the PMM scan; every subsystem that keeps
    // caches, arenas or process tables sizes them from here instead of
    // hardcoding constants.
    enum class RamTier : hcpp::u8 {
        Minimal = 0,     // 8 GB class: lean caches, conservative processes
        Standard = 1,    // 12-16 GB: desktop defaults
        Performance = 2, // 24-32 GB: generous caches, more processes
        Workstation = 3, // 52-64+ GB: big codec arenas, deep scrollback
        Max = 4,         // 86-128 GB: everything resident, max quality
    };

    struct RamTierInfo {
        RamTier tier = RamTier::Minimal;
        hcpp::u64 total_bytes = 0;
        hcpp::u64 total_gb = 0;
        // Budgets derived from the tier (in pages unless noted):
        hcpp::u32 cache_pages = 0;    // vfs/codec/compositor cache budget
        hcpp::u32 max_processes = 0;  // process table sizing hint
        hcpp::u32 arena_pages = 0;    // media decode arena budget
        hcpp::u32 scrollback_lines = 0; // shell scrollback depth
    };

    void ramtier_initialize() noexcept;
    const RamTierInfo& ramtier_info() noexcept;
    const char* ramtier_name() noexcept;
}
