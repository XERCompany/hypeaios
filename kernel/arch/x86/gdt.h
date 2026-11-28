#pragma once

#include "hcpp/types.hpp"

namespace hype::x86 {

    // Kernel-owned GDT replacing the small boot table. Selector values
    // for kernel segments match the boot layout (cs=0x18, ss=0x10) so
    // the reload is transparent; entries 4/5 add the ring3 pair and
    // entries 6/7 the 64-bit TSS descriptor (selector 0x30).
    //
    // Ring3 frame constants used when building iret frames:
    //   user cs = 0x28 | 3 = 0x2B, user ss = 0x20 | 3 = 0x23.
    constexpr hcpp::u16 user_data_selector = 0x23;
    constexpr hcpp::u16 user_code_selector = 0x2B;

    void gdt_initialize() noexcept;
    void tss_set_rsp0(hcpp::uintptr_t stack_top) noexcept;
    // Boot irq stack top — the rsp0 fallback for kernel-only threads.
    hcpp::uintptr_t tss_default_rsp0() noexcept;

}  // namespace hype::x86
