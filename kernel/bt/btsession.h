#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // bluetooth audio session glue — wires the pieces that already
    // exist into the a2dp sink chain: l2cap frames arrive from hci,
    // avdtp signaling on the control channel drives configure/start/
    // stop of the media plane, media frames on the media channel feed
    // the sbc decoder. this is the single entry point the hci rx path
    // calls for any acl payload on an audio connection.
    namespace btsession {

        enum class SessionPhase : hcpp::u8 {
            idle = 0,
            discovered,
            configured,
            open,
            streaming,
        };

        struct SessionInfo {
            SessionPhase phase;
            hcpp::u16 control_cid;
            hcpp::u16 media_cid;
            hcpp::u32 signals_handled;
            hcpp::u32 media_packets;
        };

        void btsession_init() noexcept;

        // register which l2cap channel ids belong to this session
        // (assigned during l2cap connect for psm_avdtp).
        void btsession_bind(hcpp::u16 control_cid, hcpp::u16 media_cid) noexcept;

        // single entry from the hci acl rx path: demux by cid.
        // signaling payloads are parsed as avdtp commands; media
        // payloads go straight to the a2dp sink. responses to avdtp
        // commands are queued internally.
        void btsession_acl_rx(hcpp::u16 cid, const hcpp::u8* data,
                              hcpp::size_t len) noexcept;

        // dequeue one pending avdtp response (accept frames the peer
        // waits for). returns length, 0 when empty.
        hcpp::size_t btsession_next_response(hcpp::u8* out,
                                             hcpp::size_t cap) noexcept;

        SessionInfo btsession_info() noexcept;
        bool btsession_selftest() noexcept;
    }
}
