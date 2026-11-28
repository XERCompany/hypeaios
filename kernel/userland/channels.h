#pragma once

#include "hcpp/types.hpp"

namespace hype::userland {

    // Proprietary HypeAI channel service operations (int 0xF0 gate ABI):
    //   1 channel_close   — exit the user context (handled in asm)
    //   2 channel_putc    — debug console byte in dl (handled in asm)
    //   3 channel_getc    — oldest keyboard ascii in al, 0 when empty
    //   4 channel_uptime  — monotonic uptime ns in rax
    //   5 channel_random  — entropy pool byte in al
    //   6 channel_write   — debug console string: edx=user ptr, ecx=len
    //                       (<=240), returns bytes written in rax
    //   7 channel_alloc   — ecx=pages (<=16), returns user VA in rax (0=fail)
    //   8 channel_free    — edx=user VA, ecx=pages; unmaps and releases
    // Implemented in C++ so services can use the kernel's subsystems;
    // the gate asm marshals registers and irets back to ring3.
    constexpr hcpp::u32 channel_close = 1;
    constexpr hcpp::u32 channel_putc = 2;
    constexpr hcpp::u32 channel_getc = 3;
    constexpr hcpp::u32 channel_uptime = 4;
    constexpr hcpp::u32 channel_random = 5;
    constexpr hcpp::u32 channel_write = 6;
    constexpr hcpp::u32 channel_alloc = 7;
    constexpr hcpp::u32 channel_free = 8;

}  // namespace hype::userland

extern "C" hcpp::u64 hype_gate_service(hcpp::u32 op, hcpp::u64 arg, hcpp::u64 arg2) noexcept;
