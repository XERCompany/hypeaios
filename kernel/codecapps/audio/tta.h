#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // tta lossless structural core — see tta.cc for scope notes
    struct TtaHeader {
        hcpp::u16 audio_format = 0;
        hcpp::u16 channels = 0;
        hcpp::u16 bits_per_sample = 0;
        hcpp::u32 sample_rate = 0;
        hcpp::u32 data_length = 0;
        hcpp::u32 crc32 = 0;
        hcpp::u32 frame_samples = 0;
        bool valid = false;
    };
    bool tta_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          TtaHeader& out) noexcept;
    bool tta_selftest() noexcept;
}
