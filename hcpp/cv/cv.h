#pragma once
#include "hcpp/types.hpp"
namespace hcpp::cv {
    // basic image filters on raw grayscale/rgba buffers — no deps.
    void grayscale(const hcpp::u8* rgba, hcpp::u8* gray, hcpp::u32 w, hcpp::u32 h) noexcept;
    void gaussian_blur(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8* tmp) noexcept;
    void median3(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8* tmp) noexcept;
    // sobel magnitude into out
    void sobel(const hcpp::u8* img, hcpp::u8* out, hcpp::u32 w, hcpp::u32 h) noexcept;
    // otsu threshold value 0..255
    hcpp::u8 otsu_threshold(const hcpp::u8* img, hcpp::u32 w, hcpp::u32 h) noexcept;
    void threshold(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8 t) noexcept;
    bool cv_selftest() noexcept;
}
