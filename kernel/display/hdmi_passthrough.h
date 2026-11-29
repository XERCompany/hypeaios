#pragma once
#include "hcpp/types.hpp"
namespace hype::display {
    hcpp::size_t hdmi_61937_burst(hcpp::u8* out, hcpp::size_t cap,
                                  hcpp::u8 data_type,
                                  const hcpp::u8* frame,
                                  hcpp::size_t frame_len) noexcept;
    bool hdmi_passthrough_selftest() noexcept;
}
