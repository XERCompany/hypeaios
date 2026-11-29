#include "truehd.h"
#include "kernel/serial.hpp"

// dolby truehd / mlp — lossless hdmi/blu-ray codec. spec facts from
// the published mlp documentation: major sync frames begin with a
// sync structure carrying the 24-bit signature 0xF8726F (mlp) or
// 0xF8726E (truehd with atmos extension metadata), followed by
// stream parameters (rate, channels, bit depth) in the audio
// processing units. v1 scope: sync detection + parameter parse —
// residual/matrix decode is a depth iteration, hdmi passthrough
// bitstream path documented as the realistic integration first.

namespace hype::codec::audio {
    bool truehd_parse_sync(const hcpp::u8* data, hcpp::size_t len,
                           TruehdSync& out) noexcept {
        if (len < 8 || data == nullptr) return false;
        // sync nibble structure: the f8726x signature sits in the
        // upper bits of bytes 0-2 — spec facts
        const hcpp::u32 sig = (static_cast<hcpp::u32>(data[0]) << 16) |
                              (data[1] << 8) | data[2];
        if ((sig >> 4) != 0xF8726) return false;
        out.is_truehd = (sig & 0xF) == 0xE;
        // nibbles after the signature carry rate/wordlen info packed
        // in the tail nibble region — v1 structural walk exposes the
        // raw parameter bytes for the depth iteration
        out.rate_code = (data[3] >> 4) & 0xF;
        out.channels_code = data[3] & 0xF;
        static const hcpp::u32 rates[16] = {
            48000, 96000, 192000, 0, 0, 0, 0, 0,
            44100, 88200, 176400, 0, 0, 0, 0, 0
        };
        out.sample_rate = rates[out.rate_code & 0xF];
        out.valid = true;
        return true;
    }
    bool truehd_selftest() noexcept {
        // truehd sync: f8 72 6e + rate nibble 0 (48k)
        const hcpp::u8 frame[8] = {0xF8, 0x72, 0x6E, 0x00, 0, 0, 0, 0};
        TruehdSync s;
        bool ok = truehd_parse_sync(frame, sizeof frame, s) &&
                  s.valid && s.is_truehd && s.sample_rate == 48000;
        const hcpp::u8 mlp[8] = {0xF8, 0x72, 0x6F, 0x10, 0, 0, 0, 0};
        ok = ok && truehd_parse_sync(mlp, sizeof mlp, s) &&
             !s.is_truehd && s.sample_rate == 96000;
        serial::write(ok ? "truehd selftest=ok\r\n" :
                           "truehd selftest=fail\r\n");
        return ok;
    }
}
