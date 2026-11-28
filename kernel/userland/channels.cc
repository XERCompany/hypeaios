#include "kernel/userland/channels.h"

#include "kernel/input/keyring.h"
#include "kernel/rng/entropy.h"
#include "kernel/time/timer.h"
#include "kernel/serial.hpp"

extern "C" hcpp::size_t hype_user_copy(void* dst, const void* src,
                                       hcpp::size_t count) noexcept;
#include "kernel/sched/thread.h"
#include "kernel/userland/process.h"

extern "C" hcpp::u64 hype_gate_service(hcpp::u32 op, hcpp::u64 arg, hcpp::u64 arg2) noexcept {
    switch (op) {
        case hype::userland::channel_getc:
            return static_cast<hcpp::u64>(static_cast<hcpp::u8>(hype::input::keyring_pop()));
        case hype::userland::channel_uptime:
            return hype::time::uptime_ns();
        case hype::userland::channel_random: {
            hcpp::u8 byte = 0;
            hype::rng::rng_bytes(&byte, 1);
            return byte;
        }
        case hype::userland::channel_write: {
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
