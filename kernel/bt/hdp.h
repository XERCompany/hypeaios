#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // hdp health devices — see hdp.cc for scope notes
    struct HdpMessage {
        hcpp::u8 opcode = 0;
        hcpp::u8 mdl_id = 0;
        const hcpp::u8* payload = nullptr;
        hcpp::size_t len = 0;
        bool valid = false;
    };
    bool hdp_parse_mcap(const hcpp::u8* data, hcpp::size_t len,
                        HdpMessage& out) noexcept;
    bool hdp_selftest() noexcept;
}
