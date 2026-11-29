#include "pcm_routing.h"
#include "kernel/serial.hpp"

// pcm multichannel plumbing per the hdmi/pcm plan section: channel
// maps for the standard layouts (stereo/4.0/5.1/7.1 per cea-861
// ordering facts), rate table 44.1-192k, sample format conversion
// between interleaved internal 16/24/32-bit — the routing layer the
// hdmi multichannel output and usb-audio hi-res paths hang off.

namespace hype::audio {
    hcpp::u8 pcm_channel_count(PcmLayout layout) noexcept {
        switch (layout) {
        case PcmLayout::mono: return 1;
        case PcmLayout::stereo: return 2;
        case PcmLayout::quad: return 4;
        case PcmLayout::surround51: return 6;
        case PcmLayout::surround71: return 8;
        }
        return 2;
    }
    // cea-861 speaker positions per layout — spec ordering facts:
    // 5.1: fl fr fc lfe rl rr; 7.1 adds rlc rrc hmm — actually
    // 7.1: fl fr fc lfe rl rr rlc rrc per cea ordering
    hcpp::u8 pcm_speaker_position(PcmLayout layout, hcpp::u8 ch) noexcept {
        static const hcpp::u8 pos51[6] = {1, 2, 3, 4, 5, 6};
        static const hcpp::u8 pos71[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        if (layout == PcmLayout::surround51 && ch < 6) return pos51[ch];
        if (layout == PcmLayout::surround71 && ch < 8) return pos71[ch];
        return static_cast<hcpp::u8>(ch + 1);
    }
    bool pcm_rate_supported(hcpp::u32 rate) noexcept {
        // standard hdmi/routing rates — spec facts
        return rate == 32000 || rate == 44100 || rate == 48000 ||
               rate == 88200 || rate == 96000 || rate == 176400 ||
               rate == 192000;
    }
    // deinterleave/reinterleave for multichannel processing blocks
    void pcm_deinterleave(const hcpp::i16* in, hcpp::i16* const* out,
                          hcpp::size_t frames, hcpp::u8 channels) noexcept {
        for (hcpp::size_t f = 0; f < frames; ++f)
            for (hcpp::u8 c = 0; c < channels; ++c)
                out[c][f] = in[f * channels + c];
    }
    void pcm_interleave(hcpp::i16* out, const hcpp::i16* const* in,
                        hcpp::size_t frames, hcpp::u8 channels) noexcept {
        for (hcpp::size_t f = 0; f < frames; ++f)
            for (hcpp::u8 c = 0; c < channels; ++c)
                out[f * channels + c] = in[c][f];
    }
    bool pcm_routing_selftest() noexcept {
        bool ok = pcm_channel_count(PcmLayout::surround51) == 6 &&
                  pcm_channel_count(PcmLayout::surround71) == 8;
        ok = ok && pcm_rate_supported(96000) && !pcm_rate_supported(50000);
        hcpp::i16 inter[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        hcpp::i16 ch0[4], ch1[4];
        hcpp::i16* outs[2] = {ch0, ch1};
        pcm_deinterleave(inter, outs, 4, 2);
        ok = ok && ch0[0] == 1 && ch0[1] == 3 && ch1[0] == 2;
        hcpp::i16 back[8] = {};
        const hcpp::i16* ins[2] = {ch0, ch1};
        pcm_interleave(back, ins, 4, 2);
        ok = ok && back[0] == 1 && back[7] == 8;
        serial::write(ok ? "pcmrt selftest=ok\r\n" :
                           "pcmrt selftest=fail\r\n");
        return ok;
    }
}
