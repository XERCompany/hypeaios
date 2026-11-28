#pragma once

#include "hcpp/types.hpp"

namespace hype::memory {

    constexpr hcpp::u64 vmm_present = 1ull << 0;
    constexpr hcpp::u64 vmm_writable = 1ull << 1;
    constexpr hcpp::u64 vmm_user = 1ull << 2;
    constexpr hcpp::u64 vmm_huge_page = 1ull << 7;
    constexpr hcpp::u64 vmm_noexec = 1ull << 63;

    void vmm_initialize() noexcept;
    bool vmm_initialized() noexcept;
    hcpp::uintptr_t vmm_cr3() noexcept;
    hcpp::uintptr_t vmm_kernel_cr3() noexcept;
    hcpp::uintptr_t vmm_translate(hcpp::uintptr_t virtual_address) noexcept;
    // Root-parameterized variants: walk/modify the tables of any address
    // space, not just the active one — required to populate a process's
    // user slots inside its own CR3 clone.
    bool vmm_map_page_in_root(hcpp::uintptr_t root, hcpp::uintptr_t virtual_address,
                              hcpp::uintptr_t physical_address, bool writable, bool user,
                              bool executable) noexcept;
    bool vmm_unmap_page_in_root(hcpp::uintptr_t root, hcpp::uintptr_t virtual_address) noexcept;
    bool vmm_map_page(hcpp::uintptr_t virtual_address, hcpp::uintptr_t physical_address, bool writable = true,
                      bool user = false, bool executable = true) noexcept;
    bool vmm_unmap_page(hcpp::uintptr_t virtual_address) noexcept;
    bool vmm_selftest() noexcept;

    // Per-process address spaces (processes wave, step 1): shallow clone
    // of the kernel root, CR3 switch, destroy. See vmm.cc notes.
    hcpp::uintptr_t vmm_address_space_create() noexcept;
    void vmm_address_space_destroy(hcpp::uintptr_t root) noexcept;
    void vmm_address_space_switch(hcpp::uintptr_t root) noexcept;
    bool vmm_address_space_selftest() noexcept;

}  // namespace hype::memory
