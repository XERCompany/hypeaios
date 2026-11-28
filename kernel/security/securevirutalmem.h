#pragma once

#include "hcpp/types.hpp"

namespace hype::security {

    // Secure virtual-memory region tracker. The existing VMM owns the page
    // tables; this layer adds ownership, sealing and access-verdict metadata
    // so kernel services do not map/unmap critical regions unchecked.
    constexpr hcpp::u32 secure_vmem_read = 1u << 0;
    constexpr hcpp::u32 secure_vmem_write = 1u << 1;
    constexpr hcpp::u32 secure_vmem_user = 1u << 2;
    constexpr hcpp::u32 secure_vmem_sealed = 1u << 3;

    struct SecureVirtualMemoryInfo {
        bool initialized;
        hcpp::size_t regions_mapped;
        hcpp::size_t regions_sealed;
        hcpp::size_t violations;
        bool selftest_passed;
    };

    void secure_vmem_initialize() noexcept;
    bool secure_vmem_map_region(hcpp::uintptr_t virtual_base, hcpp::size_t pages, hcpp::u32 flags,
                                hcpp::u32 owner) noexcept;
    bool secure_vmem_unmap_region(hcpp::uintptr_t virtual_base) noexcept;
    bool secure_vmem_seal_region(hcpp::uintptr_t virtual_base) noexcept;
    bool secure_vmem_validate_access(hcpp::uintptr_t address, bool write, bool user) noexcept;
    hcpp::uintptr_t secure_vmem_translate(hcpp::uintptr_t address) noexcept;
    const SecureVirtualMemoryInfo& secure_vmem_info() noexcept;
    bool secure_vmem_selftest() noexcept;

}  // namespace hype::security
