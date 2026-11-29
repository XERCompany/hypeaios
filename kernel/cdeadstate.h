#pragma once

#include "hcpp/types.hpp"
#include "kernel/panic.h"

// Dead-state snapshot: everything the machine knew at the moment it
// died, frozen into one plain struct so the report modules never touch
// live state again.

namespace hype::cdeadstate {

    constexpr hcpp::u32 deadstate_magic = 0x44454144;  // "DEAD"

    struct DeadState {
        hcpp::u32 magic;
        hcpp::u64 vector;
        hcpp::u64 error;
        hcpp::u64 rip, cs, rflags, rsp, ss;
        hcpp::u64 rax, rbx, rcx, rdx;
        hcpp::u64 rsi, rdi, rbp;
        hcpp::u64 r8, r9, r10, r11, r12, r13, r14, r15;
        hcpp::u64 cr2;
        bool has_cr2;
        bool valid;
    };

    // Freezes the exception frame into the global snapshot.
    void capture(const InterruptRegisters& regs) noexcept;

    // Marks a plain panic(reason) death without an exception frame.
    void capture_plain() noexcept;

    const DeadState& state() noexcept;

}
