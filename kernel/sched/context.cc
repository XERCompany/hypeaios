#include "kernel/sched/context.h"
namespace hype::sched {
    namespace {
        constexpr hcpp::size_t stack_size = 4096;
        alignas(16) hcpp::u8 secondary_stack[stack_size];
        hcpp::u64 main_rsp;
        hcpp::u64 secondary_rsp;
        volatile bool secondary_reached;
        volatile bool returned_to_main;
        extern "C" void hype_context_switch(hcpp::u64* save_rsp, hcpp::u64 restore_rsp) noexcept;
        void secondary_entry() noexcept {
            secondary_reached = true;
            hype_context_switch(&secondary_rsp, main_rsp);
            returned_to_main = true;
        }
        // Same initial layout as thread.cc's seed_thread_stack: FXSAVE image
        // at the aligned cookie, alloc-base back-pointer, GP frame above.
        hcpp::u64 prepare_stack(void* stack, hcpp::size_t size, ThreadEntry entry) noexcept {
            const hcpp::u64 top = reinterpret_cast<hcpp::u64>(stack) + size;
            auto* frame = reinterpret_cast<hcpp::u64*>(top - 56);
            for (int i = 0; i < 6; ++i) frame[i] = 0;
            frame[6] = reinterpret_cast<hcpp::u64>(entry);
            const hcpp::u64 alloc_base = reinterpret_cast<hcpp::u64>(frame) - 536;
            const hcpp::u64 fx = alloc_base & ~static_cast<hcpp::u64>(15);
            auto* fxmem = reinterpret_cast<hcpp::u8*>(fx);
            for (hcpp::u32 i = 0; i < 512; ++i) fxmem[i] = 0;
            fxmem[0] = 0x7F;   // FCW 0x037F
            fxmem[1] = 0x03;
            fxmem[24] = 0x80;  // MXCSR 0x1F80
            fxmem[25] = 0x1F;
            *reinterpret_cast<hcpp::u64*>(fx + 512) = alloc_base;
            return fx;
        }
    }  // namespace
    void context_initialize() noexcept {
        secondary_reached = false;
        returned_to_main = false;
        secondary_rsp = prepare_stack(secondary_stack, stack_size, secondary_entry);
    }
    bool context_selftest() noexcept {
        context_initialize();
        hype_context_switch(&main_rsp, secondary_rsp);
        return secondary_reached;
    }
    bool context_ready() noexcept { return secondary_reached; }
}  // namespace hype::sched
