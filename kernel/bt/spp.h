#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // spp/dun serial channel — see spp.cc for scope notes
    struct SppChannel {
        hcpp::u8 tx[256] = {};
        hcpp::size_t tx_len = 0;
        hcpp::u8 rx[256] = {};
        hcpp::size_t rx_len = 0;
        hcpp::u8 rfcomm_channel = 0;
        bool open = false;
    };
    hcpp::size_t spp_write(SppChannel& ch, const hcpp::u8* data,
                           hcpp::size_t len) noexcept;
    hcpp::size_t spp_read(SppChannel& ch, hcpp::u8* out,
                          hcpp::size_t cap) noexcept;
    bool spp_selftest() noexcept;
}
