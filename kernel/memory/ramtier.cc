#include "kernel/memory/ramtier.h"

#include "kernel/memory/pmm.h"
#include "kernel/serial.hpp"

namespace hype::memory {
    namespace {
        RamTierInfo info;
    }

    void ramtier_initialize() noexcept {
        const PhysicalMemoryStats stats = pmm_stats();
        info.total_bytes = stats.usable_bytes;
        info.total_gb = stats.usable_bytes / (1024ull * 1024 * 1024);

        // Tier bands matched to the machine sizes the OS targets
        // (8, 12, 14, 16, 24, 32, 52, 64, 86, 92, 128 GB).
        if (info.total_gb >= 80) {
            info.tier = RamTier::Max;
        } else if (info.total_gb >= 48) {
            info.tier = RamTier::Workstation;
        } else if (info.total_gb >= 20) {
            info.tier = RamTier::Performance;
        } else if (info.total_gb >= 10) {
            info.tier = RamTier::Standard;
        } else {
            info.tier = RamTier::Minimal;
        }

        switch (info.tier) {
            case RamTier::Max:
                info.cache_pages = 262144;   // 1 GiB caches
                info.max_processes = 512;
                info.arena_pages = 131072;   // 512 MiB decode arena
                info.scrollback_lines = 4096;
                break;
            case RamTier::Workstation:
                info.cache_pages = 131072;   // 512 MiB
                info.max_processes = 256;
                info.arena_pages = 65536;    // 256 MiB
                info.scrollback_lines = 2048;
                break;
            case RamTier::Performance:
                info.cache_pages = 32768;    // 128 MiB
                info.max_processes = 128;
                info.arena_pages = 16384;    // 64 MiB
                info.scrollback_lines = 1024;
                break;
            case RamTier::Standard:
                info.cache_pages = 8192;     // 32 MiB
                info.max_processes = 64;
                info.arena_pages = 4096;     // 16 MiB
                info.scrollback_lines = 512;
                break;
            case RamTier::Minimal:
            default:
                info.cache_pages = 2048;     // 8 MiB
                info.max_processes = 32;
                info.arena_pages = 1024;     // 4 MiB
                info.scrollback_lines = 256;
                break;
        }

        serial::write("ramtier=");
        serial::write(ramtier_name());
        serial::write(" gb=");
        serial::write_dec32(static_cast<hcpp::u32>(info.total_gb));
        serial::write("\r\n");
    }

    const RamTierInfo& ramtier_info() noexcept { return info; }

    const char* ramtier_name() noexcept {
        switch (info.tier) {
            case RamTier::Max: return "max";
            case RamTier::Workstation: return "workstation";
            case RamTier::Performance: return "performance";
            case RamTier::Standard: return "standard";
            case RamTier::Minimal: default: return "minimal";
        }
    }
}
