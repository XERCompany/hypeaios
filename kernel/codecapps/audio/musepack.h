#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // musepack structural core — see musepack.cc for scope notes
    struct MpcHeader {
        int stream_version = 0;
        hcpp::u32 frame_count = 0;
        hcpp::u32 sample_rate = 0;
        bool valid = false;
    };
    bool mpc_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          MpcHeader& out) noexcept;
    bool mpc_selftest() noexcept;
}
