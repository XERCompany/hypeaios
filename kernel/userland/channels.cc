#include "kernel/userland/channels.h"

#include "kernel/input/keyring.h"
#include "kernel/rng/entropy.h"
#include "kernel/time/timer.h"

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
