#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // bip/bpp — see bip.cc for scope notes
    struct BipCaps {
        bool jpeg = false;
        bool png = false;
        bool valid = false;
    };
    bool bip_parse_image_caps(const hcpp::u8* xml, hcpp::size_t len,
                              BipCaps& out) noexcept;
    bool bip_selftest() noexcept;
}
