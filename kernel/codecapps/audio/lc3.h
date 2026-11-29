#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // lc3 le audio — see lc3.cc for scope notes
    struct Lc3Config {
        hcpp::u32 sample_rate = 0;
        hcpp::u32 frame_us = 10000;
        bool valid = false;
    };
    bool lc3_parse_config(const hcpp::u8* data, hcpp::size_t len,
                          Lc3Config& out) noexcept;
    bool lc3_selftest() noexcept;
}
