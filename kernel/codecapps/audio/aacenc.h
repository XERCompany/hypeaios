#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // aac-lc encoder — see aacenc.cc for honest scope notes
    struct AacEncoder {
        float history[2][1024] = {};
        hcpp::u8 global_gain = 100;
        float bitrate_scale = 1.0f;
        bool initialized = false;
    };
    void aacenc_init(AacEncoder& enc) noexcept;
    hcpp::size_t aacenc_encode_frame(AacEncoder& enc, const hcpp::i16* pcm,
                                     hcpp::size_t samples,
                                     hcpp::u8* out, hcpp::size_t cap) noexcept;
    bool aacenc_selftest() noexcept;
}
