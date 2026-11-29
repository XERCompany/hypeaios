#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // shorten lossless structural core — see shorten.cc for scope notes
    struct ShnHeader {
        hcpp::u8 version = 0;
        hcpp::u8 channels = 0;
        bool valid = false;
    };
    bool shn_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          ShnHeader& out) noexcept;
    bool shn_selftest() noexcept;
}
