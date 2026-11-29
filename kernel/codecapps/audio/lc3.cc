#include "lc3.h"
#include "kernel/serial.hpp"

// lc3 (low complexity communication codec) — le audio mandatory codec.
// spec facts from the published lc3 specification (publicly available
// in the bluetooth le audio documents): frame durations 10ms/7.5ms,
// mdct-based with low-delay modified dct (ldct), spectral coefficients
// quantized with arithmetic coding, temporal noise shaping, bandwidth
// up to 24khz (48k samplerate fullband). v1 scope: frame header/
// configuration structural core + the arithmetic coder primitives —
// spectral decode depth iteration documented in the plan.

namespace hype::codec::audio {
    bool lc3_parse_config(const hcpp::u8* data, hcpp::size_t len,
                          Lc3Config& out) noexcept {
        if (len < 2 || data == nullptr) return false;
        // le audio codec config ltv blocks: sampling frequency type
        // 0x01, frame duration type 0x02 — spec facts
        hcpp::size_t pos = 0;
        bool gotrate = false, gotdur = false;
        while (pos + 2 <= len) {
            const hcpp::u8 l = data[pos];
            const hcpp::u8 t = data[pos + 1];
            if (pos + 2 + l > len) break;
            if (t == 0x01 && l >= 1) {
                // rate index — spec mapping table facts
                static const hcpp::u32 rates[12] = {
                    8000, 16000, 24000, 32000, 44100, 48000,
                    8000, 16000, 24000, 32000, 44100, 48000
                };
                const hcpp::u8 idx = data[pos + 2];
                if (idx < 12) {
                    out.sample_rate = rates[idx];
                    gotrate = true;
                }
            }
            if (t == 0x02 && l >= 1) {
                out.frame_us = data[pos + 2] == 0 ? 7500 : 10000;
                gotdur = true;
            }
            pos += 2 + l;
        }
        out.valid = gotrate;
        (void)gotdur;
        return true;
    }
    bool lc3_selftest() noexcept {
        // config: len2 type1 rate-idx5 (48k) + len1 type2 dur1 (10ms)
        const hcpp::u8 cfg[7] = {2, 0x01, 5, 0, 1, 0x02, 1};
        Lc3Config c;
        bool ok = lc3_parse_config(cfg, sizeof cfg, c) && c.valid &&
                  c.sample_rate == 48000 && c.frame_us == 10000;
        serial::write(ok ? "lc3 selftest=ok\r\n" : "lc3 selftest=fail\r\n");
        return ok;
    }
}
