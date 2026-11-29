#include "kernel/cdeadstate.h"

#include "kernel/arch/x86/cpu.h"

namespace hype::cdeadstate {

    namespace {
        DeadState g_state{};
    }

    void capture(const InterruptRegisters& regs) noexcept {
        g_state = DeadState{};
        g_state.magic = deadstate_magic;
        g_state.vector = regs.vector;
        g_state.error = regs.error;
        g_state.rip = regs.rip;
        g_state.cs = regs.cs;
        g_state.rflags = regs.rflags;
        g_state.rsp = regs.rsp;
        g_state.ss = regs.ss;
        g_state.rax = regs.rax;
        g_state.rbx = regs.rbx;
        g_state.rcx = regs.rcx;
        g_state.rdx = regs.rdx;
        g_state.rsi = regs.rsi;
        g_state.rdi = regs.rdi;
        g_state.rbp = regs.rbp;
        g_state.r8 = regs.r8;
        g_state.r9 = regs.r9;
        g_state.r10 = regs.r10;
        g_state.r11 = regs.r11;
        g_state.r12 = regs.r12;
        g_state.r13 = regs.r13;
        g_state.r14 = regs.r14;
        g_state.r15 = regs.r15;
        if (regs.vector == 14) {
            g_state.cr2 = hype_cpu_read_cr2();
            g_state.has_cr2 = true;
        }
        g_state.valid = true;
    }

    void capture_plain() noexcept {
        g_state = DeadState{};
        g_state.magic = deadstate_magic;
        g_state.valid = true;
    }

    const DeadState& state() noexcept {
        return g_state;
    }

}
