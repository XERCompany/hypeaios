#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // dts core — see dts.cc for scope notes
    struct DtsHeader {
        bool crc_present = false;
        hcpp::u8 blocks = 0;
        hcpp::u16 frame_size = 0;
        hcpp::u8 rate_code = 0;
        hcpp::u32 sample_rate = 0;
        bool valid = false;
    };
    bool dts_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          DtsHeader& out) noexcept;
    bool dts_selftest() noexcept;
}
