#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // sbc decoder — sink role. see sbcdec.cc for scope notes.
    struct SbcDecoder {
        hcpp::i32 v[2][170];
        int offset[2][16];
        long long sb_sample[16][2][8];
    };
    void sbcdec_init(SbcDecoder& dec) noexcept;
    // decode one sbc frame into interleaved 16-bit pcm.
    // returns samples per channel, 0 on structural failure.
    hcpp::size_t sbcdec_decode(SbcDecoder& dec, const hcpp::u8* data,
                               hcpp::size_t len, hcpp::i16* pcm,
                               hcpp::size_t cap) noexcept;
    bool sbcdec_selftest() noexcept;
}
