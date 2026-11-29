#include "shorten.h"
#include "kernel/serial.hpp"

// shorten (shn) lossless — structural core. format facts from the
// published shorten documentation: files start with magic "ajkg"
// followed by version byte; the bitstream is lsb-first variable-length
// coded — u32 values in "unsigned unary/offset" coding (uints: low
// bits then unary high), signed values folded. commands per block:
// verbatim/diff0-3/quit — linear prediction orders 0-3 with rice
// residual coding. decode implementation depth iteration pending.

namespace hype::codec::audio {
    bool shn_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          ShnHeader& out) noexcept {
        if (len < 5 || data == nullptr) return false;
        if (data[0] != 'a' || data[1] != 'j' || data[2] != 'k' ||
            data[3] != 'g') return false;
        out.version = data[4];
        // bytes 5+: lsb-first coded stream — channels/ftype are the
        // first uints; v1 structural walk reads version + magic only,
        // full stream parse lands with the decode iteration
        out.channels = 0;
        out.valid = out.version <= 7;
        return true;
    }
    bool shn_selftest() noexcept {
        const hcpp::u8 hdr[8] = {'a','j','k','g', 2, 0, 0, 0};
        ShnHeader h;
        const bool ok = shn_parse_header(hdr, sizeof(hdr), h) &&
                        h.valid && h.version == 2;
        serial::write(ok ? "shn selftest=ok\r\n" : "shn selftest=fail\r\n");
        return ok;
    }
}
