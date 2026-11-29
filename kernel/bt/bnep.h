#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // bnep/pan — see bnep.cc for scope notes
    struct BnepFrame {
        hcpp::u8 type = 0;
        hcpp::u8 ctrl_type = 0;
        bool has_extension = false;
        const hcpp::u8* payload = nullptr;
        hcpp::size_t len = 0;
        bool valid = false;
    };
    hcpp::size_t bnep_build_frame(hcpp::u8* out, hcpp::size_t cap,
                                  const hcpp::u8* eth_frame,
                                  hcpp::size_t eth_len) noexcept;
    bool bnep_parse_frame(const hcpp::u8* data, hcpp::size_t len,
                          BnepFrame& out) noexcept;
    bool bnep_selftest() noexcept;
}
