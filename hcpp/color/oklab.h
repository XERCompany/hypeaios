#pragma once
#include "hcpp/types.hpp"
namespace hcpp::color {
    // oklab — perceptual color space (Bjorn Ottosson's published
    // matrices are the reference facts). conversions srgb8 <-> oklab.
    struct OkLab { float L, a, b; };
    struct OkLCh { float L, C, h; };
    // linearize one srgb channel 0..1
    float srgb_to_linear(float c) noexcept;
    OkLab srgb8_to_oklab(hcpp::u8 r, hcpp::u8 g, hcpp::u8 b) noexcept;
    void oklab_to_srgb8(OkLab lab, hcpp::u8& r, hcpp::u8& g, hcpp::u8& b) noexcept;
    OkLCh oklab_to_oklch(OkLab lab) noexcept;
    OkLab oklch_to_oklab(OkLCh lch) noexcept;
    // perceptual distance in oklab space
    float oklab_distance(OkLab x, OkLab y) noexcept;
    bool oklab_selftest() noexcept;
}
