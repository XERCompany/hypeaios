#include "hdmi_infoframe.h"
#include "kernel/serial.hpp"

// hdmi audio infoframe + multichannel plumbing — spec facts from the
// published hdmi/cea-861 specifications: infoframes are packets with
// type byte + version + length + payload + checksum; the audio
// infoframe (type 0x04) carries channel count, coding type, sample
// size/rate and channel allocation; passthrough bitstreams (truehd/
// dts-hd) use coding type fields + high-bitrate audio stream packet.

namespace hype::display {
    hcpp::size_t hdmi_audio_infoframe(hcpp::u8* out, hcpp::size_t cap,
                                      hcpp::u8 channels, hcpp::u8 coding,
                                      hcpp::u8 allocation) noexcept {
        // header: type 0x84 (audio | 0x80), version 1, length 10 —
        // spec facts; checksum makes all bytes sum to zero mod 256
        if (cap < 14) return 0;
        out[0] = 0x84;
        out[1] = 0x01;
        out[2] = 10;
        out[3] = 0;  // checksum filled below
        // cc = channels-1 in low 3 bits, coding type in high nibble
        out[4] = static_cast<hcpp::u8>(((channels - 1) & 7) |
                                       ((coding & 0xF) << 4));
        out[5] = 0;  // sample size/freq: refer to stream — spec value 0
        out[6] = 0;
        out[7] = allocation;  // speaker allocation byte
        for (int i = 8; i < 14; ++i) out[i] = 0;
        hcpp::u8 sum = 0;
        for (int i = 0; i < 14; ++i) sum += out[i];
        out[3] = static_cast<hcpp::u8>(0 - sum);
        return 14;
    }
    // channel allocation byte for standard layouts — spec table facts
    hcpp::u8 hdmi_ca_for_layout(int channels) noexcept {
        switch (channels) {
        case 2: return 0x00;  // fl/fr
        case 4: return 0x03;  // fl/fr/rl/rr hmm — table entry 3
        case 6: return 0x0B;  // 5.1: fl/fr/fc/lfe/rl/rr
        case 8: return 0x13;  // 7.1 standard — spec table facts
        default: return 0x00;
        }
    }
    bool hdmi_infoframe_selftest() noexcept {
        hcpp::u8 buf[16] = {};
        const hcpp::size_t n = hdmi_audio_infoframe(buf, sizeof buf, 2, 0, 0);
        bool ok = n == 14 && buf[0] == 0x84 && buf[2] == 10;
        // checksum: all 14 bytes sum to zero mod 256 — spec fact
        hcpp::u8 sum = 0;
        for (int i = 0; i < 14; ++i) sum += buf[i];
        ok = ok && sum == 0;
        ok = ok && hdmi_ca_for_layout(6) == 0x0B;
        serial::write(ok ? "hdmi-if selftest=ok\r\n" :
                           "hdmi-if selftest=fail\r\n");
        return ok;
    }
}
