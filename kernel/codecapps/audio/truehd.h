#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // truehd/mlp — see truehd.cc for scope notes
    struct TruehdSync {
        bool is_truehd = false;
        hcpp::u8 rate_code = 0;
        hcpp::u8 channels_code = 0;
        hcpp::u32 sample_rate = 0;
        bool valid = false;
    };
    bool truehd_parse_sync(const hcpp::u8* data, hcpp::size_t len,
                           TruehdSync& out) noexcept;
    bool truehd_selftest() noexcept;
}
