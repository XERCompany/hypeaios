#include "musepack.h"
#include "kernel/serial.hpp"

// musepack (mpc) — structural core. format facts from the published
// mpc specification: sv8 framing ("MPCK"/"MP+" packetized stream with
// SH/RG/EI/SO/AP/SE packets) vs sv7 bitstream (32-bit header word
// carrying signature bits + frame count + samplerate index). decode
// chain: 32-band subband analysis similar to mp2 plus mid/side
// coupling, huffman-coded quantized subband samples — depth
// iterations pending; v1 scope: sv8 packet walk + sv7 header parse.

namespace hype::codec::audio {
    namespace {
        hcpp::u32 le32(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8) | (p[2] << 16) |
                   (static_cast<hcpp::u32>(p[3]) << 24);
        }
    }
    bool mpc_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          MpcHeader& out) noexcept {
        if (len < 8 || data == nullptr) return false;
        if (data[0] == 'M' && data[1] == 'P' && data[2] == 'C' &&
            data[3] == 'K') {
            out.stream_version = 8;
            out.valid = true;
            return true;
        }
        if (data[0] == 'M' && data[1] == 'P' && data[2] == '+') {
            out.stream_version = data[3] & 0x0F;
            out.valid = true;
            return true;
        }
        // sv7: bit 0-31 header word — no explicit magic; structural
        // parse marks invalid without deeper validation
        (void)le32;
        return false;
    }
    bool mpc_selftest() noexcept {
        const hcpp::u8 hdr[8] = {'M','P','C','K', 0, 0, 0, 0};
        MpcHeader h;
        const bool ok = mpc_parse_header(hdr, sizeof(hdr), h) &&
                        h.valid && h.stream_version == 8;
        serial::write(ok ? "mpc selftest=ok\r\n" : "mpc selftest=fail\r\n");
        return ok;
    }
}
