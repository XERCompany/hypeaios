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
    //   9 channel_pledge  — edx=capability mask to KEEP; bits can only
    //       ever be cleared, never regained (OpenBSD pledge(2)-style
    //       self-restriction). Returns the resulting mask.
    constexpr hcpp::u32 channel_pledge = 9;

    // Capability bits (HypeAI wave-B security model). Every process
    // starts with cap_all; channel_pledge intersects the mask down.
    constexpr hcpp::u64 cap_stdio = 1ull << 0;   // putc/getc/write
    constexpr hcpp::u64 cap_time = 1ull << 1;    // uptime
    constexpr hcpp::u64 cap_random = 1ull << 2;  // entropy
    constexpr hcpp::u64 cap_memory = 1ull << 3;  // alloc/free pages
    constexpr hcpp::u64 cap_all = cap_stdio | cap_time | cap_random | cap_memory;

}  // namespace hype::userland

extern "C" hcpp::u64 hype_gate_service(hcpp::u32 op, hcpp::u64 arg, hcpp::u64 arg2) noexcept;
