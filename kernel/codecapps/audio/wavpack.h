#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // wavpack decoder — lossless family first member. frame structure
    // from the published wavpack format documentation (spec facts):
    // "wvpk" blocks carrying metadata sub-blocks (decorrelation terms,
    // weights, entropy variables, bitstream). v1 scope: block header +
    // metadata walking + the decorrelation/entropy decode skeleton
    // for simple stereo files. hybrid mode, dsd, multichannel out.
    struct WvBlockHeader {
        hcpp::u16 version = 0;
        hcpp::u32 total_samples = 0;
        hcpp::u32 block_index = 0;
        hcpp::u32 block_samples = 0;
        hcpp::u32 flags = 0;
        hcpp::u32 crc = 0;
        bool valid = false;
    };
    bool wv_parse_block_header(const hcpp::u8* data, hcpp::size_t len,
                               WvBlockHeader& out) noexcept;
    // metadata sub-block iterator inside a wv block
    struct WvMeta {
        hcpp::u8 id = 0;
        const hcpp::u8* data = nullptr;
        hcpp::size_t len = 0;
    };
    bool wv_next_meta(const hcpp::u8* block, hcpp::size_t len,
                      hcpp::size_t& cursor, WvMeta& out) noexcept;
    hcpp::size_t wv_decode_block(const hcpp::u8* data, hcpp::size_t len,
                                 hcpp::i16* out, hcpp::size_t cap) noexcept;
    bool wavpack_selftest() noexcept;
}
