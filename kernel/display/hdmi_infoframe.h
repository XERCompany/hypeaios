#pragma once
#include "hcpp/types.hpp"
namespace hype::display {
    hcpp::size_t hdmi_audio_infoframe(hcpp::u8* out, hcpp::size_t cap,
                                      hcpp::u8 channels, hcpp::u8 coding,
                                      hcpp::u8 allocation) noexcept;
    hcpp::u8 hdmi_ca_for_layout(int channels) noexcept;
    bool hdmi_infoframe_selftest() noexcept;
}
