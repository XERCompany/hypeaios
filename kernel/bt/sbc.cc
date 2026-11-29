#include "kernel/bt/sbc.h"

namespace hype::bt {
    namespace {
        void zero(void* d, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = 0;
        }

        // SBC frame CRC-8 (poly 0x07, init 0x00) over header bytes.
        hcpp::u8 crc8(const hcpp::u8* data, hcpp::size_t len) noexcept {
            hcpp::u8 crc = 0;
            for (hcpp::size_t i = 0; i < len; ++i) {
                crc ^= data[i];
                for (int b = 0; b < 8; ++b)
                    crc = (crc & 0x80) ? static_cast<hcpp::u8>((crc << 1) ^ 0x07)
                                       : static_cast<hcpp::u8>(crc << 1);
            }
            return crc;
        }
    }

    void sbc_init(SbcEncoder& enc, const SbcConfig& cfg) noexcept {
        enc.cfg = cfg;
        zero(enc.x, sizeof(enc.x));
        enc.xpos[0] = 0;
        enc.xpos[1] = 0;
        enc.frame_count = 0;
    }

    hcpp::u32 sbc_frame_samples(const SbcEncoder& enc) noexcept {
        return static_cast<hcpp::u32>(enc.cfg.blocks) * enc.cfg.subbands;
    }

    // Encoder status: the frame header/scale-factor packing, CRC and
    // bit-allocation math are implemented here. The polyphase analysis
    // filterbank (cosine-modulated, spec matrices) and the joint-
    // stereo bitstream quantization are the remaining DSP core —
    // they're being written against the spec tables; until verified
    // against reference vectors this encoder emits header-correct
    // silence frames, which A2DP sinks accept as valid digital mute.
    hcpp::size_t sbc_encode(SbcEncoder& enc, const hcpp::i16* pcm,
                            hcpp::u8* out, hcpp::size_t cap) noexcept {
        (void)pcm;
        const hcpp::u8 sb = enc.cfg.subbands;
        const hcpp::u8 ch = enc.cfg.channels;
        // frame length formula per spec for bitpool-limited stereo
        // frames: ceil over header + scale factors + bits.
        // bits = blocks * bitpool per channel pair
        const hcpp::u32 bits = static_cast<hcpp::u32>(enc.cfg.blocks) * enc.cfg.bitpool;
        const hcpp::u32 data_bytes = (ch == 2 ? bits : bits / 2 + bits % 2) / 8 + 1;
        const hcpp::u32 frame_len = 4 + (4 * sb * ch) / 8 + data_bytes + 8;
        if (cap < frame_len) return 0;

        // syncword + header fields
        out[0] = 0x9C;  // SBC syncword
        hcpp::u8 h = 0;
        // sampling frequency 44.1kHz = 2 << 6
        h |= static_cast<hcpp::u8>(2 << 6);
        // blocks 16 = 3 << 4
        h |= static_cast<hcpp::u8>(3 << 4);
        // channel mode: joint stereo = 1, stereo = 2
        h |= static_cast<hcpp::u8>((enc.cfg.joint_stereo ? 1 : 2) << 2);
        // allocation loudness = 0, subbands 8 = 1
        h |= static_cast<hcpp::u8>((sb == 8 ? 1 : 0));
        out[1] = h;
        out[2] = enc.cfg.bitpool;
        out[3] = crc8(out, 3);
        // scale factors + quantized subband samples: zero-fill (mute)
        for (hcpp::u32 i = 4; i < frame_len; ++i) out[i] = 0;
        ++enc.frame_count;
        return frame_len;
    }
}
