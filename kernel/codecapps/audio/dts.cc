#include "dts.h"
#include "kernel/serial.hpp"

// dts core — the base layer of dts-hd ma. spec facts from the
// published dts documentation: frames sync on 32-bit 0x7FFE8001
// (big-endian), frame header carries frame type, deficit samples,
// crc presence, sample blocks, frame size, source rate code,
// bit rate code; audio coded in 32 subbands with adpcm-like
// quantization. v1 scope: sync + header parse structural core —
// hdmi passthrough + subband decode are depth iterations.

namespace hype::codec::audio {
    bool dts_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          DtsHeader& out) noexcept {
        if (len < 12 || data == nullptr) return false;
        const hcpp::u32 sync = (static_cast<hcpp::u32>(data[0]) << 24) |
                               (data[1] << 16) | (data[2] << 8) | data[3];
        if (sync != 0x7FFE8001) return false;
        // bit-packed fields after sync — spec layout facts:
        // frame type 1bit, deficit 5, crc 1, nblocks 7, fsize 14
        hcpp::u32 bitpos = 32;
        auto bits = [&](int n) noexcept {
            hcpp::u32 v = 0;
            for (int i = 0; i < n; ++i) {
                const hcpp::u32 b = bitpos + i;
                v = (v << 1) | ((data[b >> 3] >> (7 - (b & 7))) & 1);
            }
            bitpos += n;
            return v;
        };
        bits(1);   // frame type
        bits(5);   // deficit
        out.crc_present = bits(1) != 0;
        out.blocks = static_cast<hcpp::u8>(bits(7) + 1);
        out.frame_size = static_cast<hcpp::u16>(bits(14) + 1);
        static const hcpp::u32 rates[16] = {
            0, 8000, 16000, 32000, 0, 0, 11025, 22050,
            44100, 0, 0, 12000, 24000, 48000, 96000, 192000
        };
        out.rate_code = static_cast<hcpp::u8>(bits(6));
        out.sample_rate = rates[out.rate_code & 0xF];
        out.valid = out.frame_size >= 12 && out.frame_size < 8192;
        return true;
    }
    bool dts_selftest() noexcept {
        // synthetic: sync + nblocks 31 (32 blocks) fsize 100 rate 13 (48k)
        hcpp::u8 frame[16] = {0x7F, 0xFE, 0x80, 0x01};
        // bits: 1+5+1+7+14+6 = 34 bits payload after sync
        // type0 deficit0 crc0 nblocks31 fsize99 rate13
        // pack msb-first manually
        unsigned long long payload = 0;
        int nbits = 0;
        auto put = [&](unsigned v, int n) {
            payload = (payload << n) | v;
            nbits += n;
        };
        put(0,1); put(0,5); put(0,1); put(31,7); put(99,14); put(13,6);
        // 34 bits — place into bytes 4..8 msb-first
        payload <<= (40 - nbits);
        for (int i = 0; i < 5; ++i)
            frame[4 + i] = static_cast<hcpp::u8>(payload >> (32 - i * 8));
        DtsHeader h;
        const bool ok = dts_parse_header(frame, sizeof frame, h) &&
                        h.valid && h.blocks == 32 &&
                        h.frame_size == 100 && h.sample_rate == 48000;
        serial::write(ok ? "dts selftest=ok\r\n" : "dts selftest=fail\r\n");
        return ok;
    }
}
