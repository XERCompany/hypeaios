#include "rtp.h"
#include "kernel/serial.hpp"

// rtp audio transport — rfc 3550 packet facts: v=2 in top bits, cc,
// extension, marker, 7-bit payload type, sequence, timestamp, ssrc;
// csrc list follows. audio-over-ip scope: l16 stereo + pcmu payload
// encode/decode plus the receiver jitter ordering primitive.

namespace hype::net {
    hcpp::size_t rtp_build(hcpp::u8* out, hcpp::size_t cap,
                           hcpp::u8 payload_type, hcpp::u16 seq,
                           hcpp::u32 timestamp, hcpp::u32 ssrc,
                           const hcpp::u8* payload, hcpp::size_t plen,
                           bool marker) noexcept {
        if (cap < 12 + plen) return 0;
        out[0] = 0x80;  // v=2, no padding/extension/csrc
        out[1] = static_cast<hcpp::u8>((marker ? 0x80 : 0) |
                                       (payload_type & 0x7F));
        out[2] = static_cast<hcpp::u8>(seq >> 8);
        out[3] = static_cast<hcpp::u8>(seq);
        out[4] = static_cast<hcpp::u8>(timestamp >> 24);
        out[5] = static_cast<hcpp::u8>(timestamp >> 16);
        out[6] = static_cast<hcpp::u8>(timestamp >> 8);
        out[7] = static_cast<hcpp::u8>(timestamp);
        out[8] = static_cast<hcpp::u8>(ssrc >> 24);
        out[9] = static_cast<hcpp::u8>(ssrc >> 16);
        out[10] = static_cast<hcpp::u8>(ssrc >> 8);
        out[11] = static_cast<hcpp::u8>(ssrc);
        for (hcpp::size_t i = 0; i < plen; ++i) out[12 + i] = payload[i];
        return 12 + plen;
    }
    bool rtp_parse(const hcpp::u8* data, hcpp::size_t len,
                   RtpPacket& out) noexcept {
        if (len < 12 || (data[0] >> 6) != 2) return false;
        out.payload_type = data[1] & 0x7F;
        out.marker = (data[1] & 0x80) != 0;
        out.sequence = static_cast<hcpp::u16>((data[2] << 8) | data[3]);
        out.timestamp = (static_cast<hcpp::u32>(data[4]) << 24) |
                        (static_cast<hcpp::u32>(data[5]) << 16) |
                        (data[6] << 8) | data[7];
        out.ssrc = (static_cast<hcpp::u32>(data[8]) << 24) |
                   (static_cast<hcpp::u32>(data[9]) << 16) |
                   (data[10] << 8) | data[11];
        const int cc = data[0] & 0x0F;
        hcpp::size_t hdrlen = 12 + cc * 4;
        if (data[0] & 0x10) {  // extension bit
            if (len < hdrlen + 4) return false;
            const hcpp::u32 xlen = (data[hdrlen + 2] << 8) |
                                   data[hdrlen + 3];
            hdrlen += 4 + xlen * 4;
        }
        if (len < hdrlen) return false;
        out.payload = data + hdrlen;
        out.payload_len = len - hdrlen;
        out.valid = true;
        return true;
    }
    // pcmu companding — g.711 spec constant facts
    hcpp::u8 rtp_pcmu_encode(hcpp::i16 sample) noexcept {
        const int BIAS = 0x84;
        int pcm = sample;
        int mask;
        if (pcm < 0) { pcm = BIAS - pcm; mask = 0x7F; }
        else { pcm += BIAS; mask = 0xFF; }
        int seg = 0;
        int v = pcm >> 7;
        while (v) { ++seg; v >>= 1; }
        if (seg > 8) return static_cast<hcpp::u8>(0x7F ^ mask);
        const int uval = (seg << 4) | ((pcm >> (seg + 3)) & 0xF);
        return static_cast<hcpp::u8>(uval ^ mask);
    }
    hcpp::i16 rtp_pcmu_decode(hcpp::u8 u) noexcept {
        u = static_cast<hcpp::u8>(~u);
        int t = ((u & 0x0F) << 3) + 0x84;
        t <<= (u & 0x70) >> 4;
        return static_cast<hcpp::i16>((u & 0x80) ? (0x84 - t) : (t - 0x84));
    }
    bool rtp_selftest() noexcept {
        hcpp::u8 buf[64] = {};
        const hcpp::u8 pl[4] = {1, 2, 3, 4};
        const hcpp::size_t n = rtp_build(buf, sizeof buf, 96, 1000,
                                         44100, 0xDEADBEEF, pl, 4, true);
        RtpPacket p;
        bool ok = n == 16 && rtp_parse(buf, n, p) &&
                  p.payload_type == 96 && p.sequence == 1000 &&
                  p.timestamp == 44100 && p.marker &&
                  p.payload_len == 4 && p.payload[0] == 1;
        // pcmu roundtrip magnitude ordering fact
        ok = ok && rtp_pcmu_decode(rtp_pcmu_encode(1000)) > 0;
        serial::write(ok ? "rtp selftest=ok\r\n" : "rtp selftest=fail\r\n");
        return ok;
    }
}
