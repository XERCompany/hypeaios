#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // avrcp -> a2dp session control glue: passthrough ops from the
    // phone (or headset buttons in source mode) drive the media
    // session — play/pause gate the a2dp stream, volume ops scale the
    // mixer gain. self-contained: l2cap hands frames to
    // avctl_handle_ct, responses go back out the same channel.
    namespace avctl {
        enum class Playback : hcpp::u8 {
            stopped = 0,
            playing,
            paused,
        };

        struct AvctlState {
            Playback playback;
            hcpp::u8 volume_pct;     // 0..100 absolute volume
            hcpp::u32 ops_handled;
            hcpp::u32 ops_unknown;
        };

        void avctl_init() noexcept;

        // handle one incoming av/c control frame (avctp payload).
        // fills rsp with the response frame when one is due; returns
        // response length, 0 = no response.
        hcpp::size_t avctl_handle(const hcpp::u8* data, hcpp::size_t len,
                                  hcpp::u8* rsp, hcpp::size_t cap) noexcept;

        // absolute volume from the controller (0..127 per avrcp 1.4)
        void avctl_set_volume(hcpp::u8 avrcp_vol) noexcept;

        AvctlState avctl_state() noexcept;
        bool avctl_selftest() noexcept;
    }
}
