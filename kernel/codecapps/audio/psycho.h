#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    float psycho_bark(float hz) noexcept;
    float psycho_ath_db(int band) noexcept;
    float psycho_masking_db(float signal_db, int band, int target) noexcept;
    bool psycho_selftest() noexcept;
}
