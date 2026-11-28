#include "kernel/userland/channels.h"

#include "kernel/input/keyring.h"
#include "kernel/rng/entropy.h"
#include "kernel/time/timer.h"
#include "kernel/sched/thread.h"
#include "kernel/userland/process.h"

extern "C" hcpp::u64 hype_gate_service(hcpp::u32 op, hcpp::u32) noexcept {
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
