#include "kernel/userland/channels.h"

#include "kernel/input/keyring.h"
#include "kernel/rng/entropy.h"
#include "kernel/time/timer.h"
#include "kernel/serial.hpp"

extern "C" hcpp::size_t hype_user_copy(void* dst, const void* src,
                                       hcpp::size_t count) noexcept;
#include "kernel/sched/thread.h"
#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"
#include "kernel/arch/x86/cpu.h"
#include "kernel/userland/process.h"

namespace {

    // Capability lookup for the calling process: kernel threads and
    // unknown contexts are unrestricted (they are the TCB anyway).
    hcpp::u64 caller_caps() noexcept {
        hype::sched::Thread* cur = hype::sched::current();
        if (cur == nullptr || cur->user_ctx == nullptr) {
            return hype::userland::cap_all;
        }
        return static_cast<hype::userland::Process*>(cur->user_ctx)->caps;
    }

    bool cap_allows(hcpp::u64 caps, hcpp::u64 need) noexcept {
        return (caps & need) == need;
    }

}

extern "C" hcpp::u64 hype_gate_service(hcpp::u32 op, hcpp::u64 arg, hcpp::u64 arg2) noexcept {
    const hcpp::u64 caps = caller_caps();
    switch (op) {
        case hype::userland::channel_pledge: {
            // OpenBSD pledge(2) semantics: the mask can only shrink.
            hype::sched::Thread* cur = hype::sched::current();
            if (cur == nullptr || cur->user_ctx == nullptr) return caps;
            auto* p = static_cast<hype::userland::Process*>(cur->user_ctx);
            p->caps &= arg;
            serial::write("pledge pid=");
            serial::write_dec32(p->pid);
            serial::write(" caps=");
            serial::write_hex64(p->caps);
            serial::write("\r\n");
            return p->caps;
        }
        case hype::userland::channel_getc:
            if (!cap_allows(caps, hype::userland::cap_stdio)) return 0;
            return static_cast<hcpp::u64>(static_cast<hcpp::u8>(hype::input::keyring_pop()));
        case hype::userland::channel_uptime:
            if (!cap_allows(caps, hype::userland::cap_time)) return 0;
            return hype::time::uptime_ns();
        case hype::userland::channel_random: {
            if (!cap_allows(caps, hype::userland::cap_random)) return 0;
            hcpp::u8 byte = 0;
            hype::rng::rng_bytes(&byte, 1);
            return byte;
        }
        case hype::userland::channel_write: {
            if (!cap_allows(caps, hype::userland::cap_stdio)) return 0;
            // SMAP-aware copy out of the process address space (the
            // gate runs under the caller's CR3, so the user pointer is
            // directly valid); bounded into a kernel buffer, emitted on
            // the kernel debug console.
            constexpr hcpp::u32 cap = 240;
            const hcpp::u32 len = arg2 < cap ? static_cast<hcpp::u32>(arg2) : cap;
            if (len == 0) return 0;
            char buf[cap + 1];
            hype_user_copy(buf, reinterpret_cast<const void*>(arg), len);
            buf[len] = '\0';
            serial::write(buf);
            return len;
        }
        case hype::userland::channel_alloc: {
            if (!cap_allows(caps, hype::userland::cap_memory)) return 0;
            // Raw memory service: physical pages mapped user-accessible
            // RW at the process bump-allocator top, inside the CALLER's
            // address space (the gate runs under the process CR3).
            hype::sched::Thread* cur = hype::sched::current();
            if (cur == nullptr || cur->user_ctx == nullptr) return 0;
            auto* p = static_cast<hype::userland::Process*>(cur->user_ctx);
            const hcpp::u32 pages = arg2 <= 16 ? static_cast<hcpp::u32>(arg2) : 16;
            if (pages == 0) return 0;
            const hcpp::uintptr_t phys = hype::memory::pmm_allocate_pages(pages);
            if (phys == 0) return 0;
            const hcpp::uintptr_t va = p->alloc_va;
            bool mapped = true;
            for (hcpp::u32 pg = 0; pg < pages && mapped; ++pg) {
                mapped = hype::memory::vmm_map_page_in_root(
                    hype_cpu_read_cr3(), va + pg * hype::memory::page_size,
                    phys + pg * hype::memory::page_size, true, true, false);
            }
            if (!mapped) return 0;
            p->alloc_va = va + pages * hype::memory::page_size;
            return va;
        }
        case hype::userland::channel_free: {
            if (!cap_allows(caps, hype::userland::cap_memory)) return 0;
            hype::sched::Thread* cur = hype::sched::current();
            if (cur == nullptr || cur->user_ctx == nullptr) return 0;
            const hcpp::u32 pages = arg2 <= 16 ? static_cast<hcpp::u32>(arg2) : 16;
            const hcpp::uintptr_t cr3 = hype_cpu_read_cr3();
            (void)cr3;
            hcpp::u32 freed = 0;
            for (hcpp::u32 pg = 0; pg < pages; ++pg) {
                const hcpp::uintptr_t va = arg + pg * hype::memory::page_size;
                const hcpp::uintptr_t phys = hype::memory::vmm_translate(va);
                if (phys == 0) continue;
                hype::memory::vmm_unmap_page_in_root(cr3, va);
                hype::memory::pmm_free_pages(phys, 1);
                ++freed;
            }
            return freed;
        }
        default:
            return 0;
    }
}

// channel_close resolver (multiproc wave): when the current scheduler
// thread carries a user_ctx process, closing the channel means the
// process is done — mark it exited and kill the thread through the
// scheduler, never returning. Legacy one-shot ring3 entries (the boot
// smoke test runs on a thread without user_ctx) return 1 and the gate
// resumes their saved continuation instead.
extern "C" hcpp::u64 hype_gate_close() noexcept {
    hype::sched::Thread* cur = hype::sched::current();
    if (cur != nullptr && cur->user_ctx != nullptr) {
        auto* p = static_cast<hype::userland::Process*>(cur->user_ctx);
        p->state = hype::userland::ProcessState::Exited;
        p->exit_code = 1;
        hype::sched::exit();  // noreturn — the irq frame is abandoned
    }
    return 1;
}
