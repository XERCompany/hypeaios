#pragma once

#include "hcpp/types.hpp"

namespace hype::codec::audio {

    // LDAC structural documentation header — Sony's proprietary hires
    // codec (990/660/330 kbps). frame format facts from public a2dp
    // literature: header carries sample rate index, channel config
    // (mono/dual/stereo), frame length depends on bitrate mode; the
    // codec core is a proprietary mdct-domain scheme not documented
    // in public specifications. a real decoder cannot be implemented
    // from open documentation — this header marks the integration
    // point where a licensed implementation would plug into the a2dp
    // sink path. lhdc/llac are in the same position.
    struct LdacFrameInfo {
        hcpp::u8 sample_rate_index = 0;  // 0=44.1k 1=48k 2=88.2k 3=96k
        hcpp::u8 channel_config = 0;     // 0 mono 1 dual 2 stereo
        bool valid = false;
    };

    bool ldac_parse_frame_header(const hcpp::u8* data, hcpp::size_t len,
                                 LdacFrameInfo& info) noexcept;
}
