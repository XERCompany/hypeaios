#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    struct XtalkCanceler {
        float delay_l = 0, delay_r = 0;
        float lp_l = 0, lp_r = 0;
        float atten = 0.35f;
        int delay = 3;
        hcpp::size_t pos = 0;
        float ring_l[64] = {};
        float ring_r[64] = {};
    };
    void xtalk_init(XtalkCanceler& x) noexcept;
    void xtalk_process(XtalkCanceler& x, hcpp::i16* interleaved,
                       hcpp::size_t frames) noexcept;
    bool xtalk_selftest() noexcept;
    inline float dl_unused_guard() noexcept { return 0.f; }
}
