#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // SBC codec (A2DP mandatory codec, Bluetooth spec appendix). This
    // is the encoder for the source role: PCM in, SBC frames out —
    // the OOBE "Bluetooth Audio Output" path.
    //
    // Standard A2DP config: 44.1 kHz, stereo/joint-stereo, 8 subbands,
    // 16 blocks, loudness allocation, bitpool 53 (328 kbps stereo).
    struct SbcConfig {
        hcpp::u8 subbands = 8;      // 4 or 8
        hcpp::u8 blocks = 16;       // 4/8/12/16
        hcpp::u8 channels = 2;      // 1=mono 2=stereo
        hcpp::u8 bitpool = 53;
        hcpp::u32 sample_rate = 44100;
        bool joint_stereo = true;
    };

    struct SbcEncoder {
        SbcConfig cfg;
        // analysis filterbank state: 10 * subbands delay line per ch
        hcpp::i32 x[2][80 * 2];
        hcpp::size_t xpos[2];
        hcpp::u8 frame_count;
    };

    void sbc_init(SbcEncoder& enc, const SbcConfig& cfg) noexcept;

    // Encode one block of PCM (blocks*subbands samples per channel,
    // interleaved stereo 16-bit) into one SBC frame. Returns frame
    // byte count written to out.
    hcpp::size_t sbc_encode(SbcEncoder& enc, const hcpp::i16* pcm,
                            hcpp::u8* out, hcpp::size_t cap) noexcept;

    // PCM samples per channel consumed per frame.
    hcpp::u32 sbc_frame_samples(const SbcEncoder& enc) noexcept;
}
