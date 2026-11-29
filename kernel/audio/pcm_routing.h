#pragma once
#include "hcpp/types.hpp"
namespace hype::audio {
    // pcm multichannel routing — see pcm_routing.cc for scope notes
    enum class PcmLayout : hcpp::u8 {
        mono = 0, stereo = 1, quad = 2, surround51 = 3, surround71 = 4
    };
    hcpp::u8 pcm_channel_count(PcmLayout layout) noexcept;
    hcpp::u8 pcm_speaker_position(PcmLayout layout, hcpp::u8 ch) noexcept;
    bool pcm_rate_supported(hcpp::u32 rate) noexcept;
    void pcm_deinterleave(const hcpp::i16* in, hcpp::i16* const* out,
                          hcpp::size_t frames, hcpp::u8 channels) noexcept;
    void pcm_interleave(hcpp::i16* out, const hcpp::i16* const* in,
                        hcpp::size_t frames, hcpp::u8 channels) noexcept;
    bool pcm_routing_selftest() noexcept;
}
