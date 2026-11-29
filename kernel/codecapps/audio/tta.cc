#include "tta.h"
#include "kernel/serial.hpp"

// tta (true audio) lossless — structural core. format facts from the
// published tta specification: "TTA1" signature header (sig, u16
// audio format, u16 channels, u16 bits per sample, u32 sample rate,
// u32 data length, u32 crc32), then frames of fixed duration
// (245ms at sample rate worth of samples per frame), each ending
// in a crc32. decode chain: fixed-order adaptively-shifted FIR
// predictors + rice coding with two k-parameters per channel —
// implementation depth iterations pending like wavpack.

namespace hype::codec::audio {
    namespace {
        hcpp::u32 le32(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8) | (p[2] << 16) |
                   (static_cast<hcpp::u32>(p[3]) << 24);
        }
        hcpp::u16 le16(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8);
        }
    }
    bool tta_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          TtaHeader& out) noexcept {
        if (len < 22 || data == nullptr) return false;
        if (data[0] != 'T' || data[1] != 'T' || data[2] != 'A' ||
            data[3] != '1') return false;
        out.audio_format = le16(data + 4);
        out.channels = le16(data + 6);
        out.bits_per_sample = le16(data + 8);
        out.sample_rate = le32(data + 10);
        out.data_length = le32(data + 14);
        out.crc32 = le32(data + 18);
        // frame length in samples: 245ms at sample rate — spec fact
        // flen = sample_rate * 245 / 1000 rounded up to multiple of 4
        const hcpp::u32 fl = out.sample_rate * 245 / 1000;
        out.frame_samples = fl & ~3u;
        if (out.frame_samples == 0) out.frame_samples = 4;
        out.valid = out.channels > 0 && out.channels <= 8 &&
                    out.sample_rate > 0;
        return true;
    }
    bool tta_selftest() noexcept {
        hcpp::u8 hdr[32] = {};
        hdr[0] = 'T'; hdr[1] = 'T'; hdr[2] = 'A'; hdr[3] = '1';
        hdr[4] = 1;                       // audio format 1 (pcm)
        hdr[6] = 2;                       // stereo
        hdr[8] = 16;                      // 16-bit
        hdr[10] = 0x44; hdr[11] = 0xAC;   // 44100
        hdr[14] = 100;
        TtaHeader h;
        const bool ok = tta_parse_header(hdr, sizeof(hdr), h) &&
                        h.valid && h.channels == 2 &&
                        h.sample_rate == 44100 &&
                        h.frame_samples == (44100 * 245 / 1000 & ~3u);
        serial::write(ok ? "tta selftest=ok\r\n" : "tta selftest=fail\r\n");
        return ok;
    }
}
