#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // monkey's audio — see ape.cc for scope notes
    struct ApeHeader {
        hcpp::u16 version = 0;
        hcpp::u16 compression = 0;
        hcpp::u16 bits = 0;
        hcpp::u16 channels = 0;
        hcpp::u32 sample_rate = 0;
        hcpp::u32 total_frames = 0;
        hcpp::u32 blocks_per_frame = 0;
        bool valid = false;
    };
    bool ape_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          ApeHeader& out) noexcept;
    bool ape_selftest() noexcept;
}
