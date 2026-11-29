#pragma once
#include "hcpp/types.hpp"
namespace hcpp::display {
    struct IccTag {
        hcpp::u32 signature = 0;
        hcpp::u32 offset = 0;
        hcpp::u32 size = 0;
    };
    struct IccProfile {
        hcpp::u32 size = 0;
        hcpp::u8 version_major = 0, version_minor = 0;
        hcpp::u32 device_class = 0;
        hcpp::u32 color_space = 0;
        hcpp::u32 pcs = 0;
        hcpp::u32 tag_count = 0;
        IccTag tags[32] = {};
        bool valid = false;
    };
    bool icc_parse(const hcpp::u8* data, hcpp::size_t len,
                   IccProfile& out) noexcept;
    bool icc_selftest() noexcept;
}
