#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // AVRCP — Audio/Video Remote Control Profile (AV/C over L2CAP
    // psm 23). Controller role sends passthrough ops (play/pause/
    // next...) and vendor-dependent metadata queries; target role
    // parses and answers. v1 scope: avrcp 1.3 passthrough + metadata
    // elements + notifications registration.
    namespace avrcp_op {
        constexpr hcpp::u8 play        = 0x44;
        constexpr hcpp::u8 stop        = 0x45;
        constexpr hcpp::u8 pause       = 0x46;
        constexpr hcpp::u8 next        = 0x4B;
        constexpr hcpp::u8 prev        = 0x4C;
        constexpr hcpp::u8 vol_up      = 0x41;
        constexpr hcpp::u8 vol_down    = 0x42;
    }

    namespace avrcp_pdu {
        constexpr hcpp::u8 get_capabilities       = 0x10;
        constexpr hcpp::u8 list_player_attrs      = 0x11;
        constexpr hcpp::u8 get_element_attributes = 0x20;
        constexpr hcpp::u8 get_play_status        = 0x30;
        constexpr hcpp::u8 register_notification  = 0x31;
    }

    namespace avrcp_event {
        constexpr hcpp::u8 playback_status = 0x01;
        constexpr hcpp::u8 track_changed   = 0x02;
        constexpr hcpp::u8 volume_changed  = 0x0D;
    }

    // av/c frame: ctype(4) subunit(5) opcode(8) operands...
    // ctype values: 0 control, 1 status in, 8 not implemented,
    // 9 accepted, 0xC stable/frame
    struct AvrcpFrame {
        hcpp::u8 ctype = 0;
        hcpp::u8 opcode = 0;
        hcpp::u8 operands[48];
        hcpp::size_t operands_len = 0;
    };

    // build a passthrough control command frame (press or release)
    hcpp::size_t avrcp_build_passthrough(hcpp::u8 op, bool release,
                                         hcpp::u8* out, hcpp::size_t cap) noexcept;

    // build a vendor-dependent pdu command
    hcpp::size_t avrcp_build_pdu(hcpp::u8 pdu_id, const hcpp::u8* params,
                                 hcpp::size_t params_len,
                                 hcpp::u8* out, hcpp::size_t cap) noexcept;

    // build GetElementAttributes request (title/artist/album/duration)
    hcpp::size_t avrcp_build_get_element_attributes(hcpp::u8* out,
                                                    hcpp::size_t cap) noexcept;

    bool avrcp_parse(const hcpp::u8* data, hcpp::size_t len,
                     AvrcpFrame& out) noexcept;

    // target-side: parse incoming control command, fill response.
    // returns response length (0 = no response needed)
    hcpp::size_t avrcp_target_handle(const hcpp::u8* data, hcpp::size_t len,
                                     hcpp::u8* rsp, hcpp::size_t cap,
                                     bool* is_passthrough, hcpp::u8* op_out) noexcept;

    // metadata attribute ids
    namespace avrcp_attr {
        constexpr hcpp::u32 title    = 0x01;
        constexpr hcpp::u32 artist   = 0x02;
        constexpr hcpp::u32 album    = 0x03;
        constexpr hcpp::u32 duration = 0x07;
    }

    void avrcp_selftest() noexcept;
}
