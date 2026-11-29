#pragma once

#include "hcpp/types.hpp"

namespace hype::display {

    // HDMI audio discovery via EDID CEA-861 extension: Short Audio
    // Descriptors declare what the sink accepts (format, channels,
    // rates, bit depths); the speaker allocation block maps which
    // physical speakers exist. hdmi versions facts (plan research):
    // pcm baseline mandatory since 1.0 (2ch 32/44.1/48), bitstream
    // pass-through of compressed formats from 1.3, earc in 2.1.
    namespace hdmi_audio_fmt {
        constexpr hcpp::u8 pcm       = 1;
        constexpr hcpp::u8 ac3       = 2;
        constexpr hcpp::u8 mpeg1     = 3;
        constexpr hcpp::u8 mp3       = 4;
        constexpr hcpp::u8 mpeg2     = 5;
        constexpr hcpp::u8 aac_lc    = 6;
        constexpr hcpp::u8 dts       = 7;
        constexpr hcpp::u8 atrac     = 8;
        constexpr hcpp::u8 dsd       = 9;
        constexpr hcpp::u8 eac3      = 10;
        constexpr hcpp::u8 dts_hd    = 11;
        constexpr hcpp::u8 mlp_truehd = 12;
        constexpr hcpp::u8 dst       = 13;
        constexpr hcpp::u8 wma_pro   = 14;
    }

    struct HdmiSad {
        hcpp::u8 format = 0;
        hcpp::u8 max_channels = 0;   // actual channel count = value+1
        hcpp::u8 rates_mask = 0;     // bit0=32k bit1=44.1 bit2=48 ...
        hcpp::u8 extra = 0;          // bit depths for pcm / max bitrate
    };

    struct HdmiAudioCaps {
        HdmiSad sad[10];
        hcpp::size_t sad_count = 0;
        hcpp::u8 speaker_mask = 0;   // fl/fr/lfe/fc/rl/rr...
        bool valid = false;
    };

    // parse a full edid (base block + cea extension blocks) collecting
    // audio capabilities. handles the data-block walking inside cea
    // blocks: tag 1 = audio sad list, tag 3 = vendor specific (speaker
    // allocation lives in the cea header bytes).
    bool hdmi_parse_edid_audio(const hcpp::u8* edid, hcpp::size_t len,
                               HdmiAudioCaps& out) noexcept;

    bool hdmi_supports_format(const HdmiAudioCaps& caps, hcpp::u8 format,
                              hcpp::u8 channels) noexcept;
    bool hdmi_supports_rate(const HdmiAudioCaps& caps, hcpp::u8 format,
                            hcpp::u32 rate) noexcept;

    bool hdmi_selftest() noexcept;
}
