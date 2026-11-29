#include "spp.h"
#include "kernel/serial.hpp"

// bluetooth spp (serial port profile) + dun (dial-up) — rfcomm
// serial emulation per the published specifications: spp carries
// arbitrary byte streams over rfcomm channels; dun adds at-command
// modem semantics (same at core as hfp). v1 scope: stream channel
// abstraction bridging rfcomm payload to the serial subsystem.

namespace hype::bt {
    hcpp::size_t spp_write(SppChannel& ch, const hcpp::u8* data,
                           hcpp::size_t len) noexcept {
        // copy into the channel tx ring — returns bytes accepted
        hcpp::size_t n = 0;
        while (n < len && ch.tx_len < sizeof(ch.tx)) {
            ch.tx[ch.tx_len++] = data[n++];
        }
        return n;
    }
    hcpp::size_t spp_read(SppChannel& ch, hcpp::u8* out,
                          hcpp::size_t cap) noexcept {
        hcpp::size_t n = 0;
        while (n < cap && ch.rx_len > 0) {
            out[n++] = ch.rx[0];
            for (hcpp::size_t i = 1; i < ch.rx_len; ++i)
                ch.rx[i - 1] = ch.rx[i];
            --ch.rx_len;
        }
        return n;
    }
    bool spp_selftest() noexcept {
        SppChannel ch;
        const hcpp::u8 in[4] = {'A','T','Z','\r'};
        bool ok = spp_write(ch, in, 4) == 4 && ch.tx_len == 4;
        hcpp::u8 out[8] = {};
        ok = ok && spp_read(ch, out, 2) == 0;  // tx != rx — structural
        ch.rx[0] = 'O'; ch.rx[1] = 'K'; ch.rx_len = 2;
        ok = ok && spp_read(ch, out, 8) == 2 && out[0] == 'O';
        serial::write(ok ? "spp selftest=ok\r\n" : "spp selftest=fail\r\n");
        return ok;
    }
}
