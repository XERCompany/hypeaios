#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // L2CAP (Logical Link Control and Adaptation Protocol, Core Spec
    // Vol 3 Part A): channel mux over ACL. Basic-header layout:
    // length(2) channel_id(2) payload. Signaling channel CID 0x0001.
    namespace l2cap {
        constexpr hcpp::u16 cid_signaling = 0x0001;
        constexpr hcpp::u16 cid_avdtp = 0x0019;    // A2DP control (typical)
        constexpr hcpp::u16 cid_att = 0x0004;

        constexpr hcpp::u8 sig_conn_req = 0x02;
        constexpr hcpp::u8 sig_conn_resp = 0x03;
        constexpr hcpp::u8 sig_config_req = 0x04;
        constexpr hcpp::u8 sig_config_resp = 0x05;
        constexpr hcpp::u8 sig_disconn_req = 0x06;
        constexpr hcpp::u8 sig_disconn_resp = 0x07;
        constexpr hcpp::u8 sig_info_req = 0x0A;

        constexpr hcpp::u16 psm_avdtp = 0x0019;
        constexpr hcpp::u16 psm_hid_control = 0x0011;
        constexpr hcpp::u16 psm_hid_interrupt = 0x0013;

        // Build an L2CAP frame (B-frame) around a payload.
        hcpp::size_t build_frame(hcpp::u8* out, hcpp::size_t cap,
                                 hcpp::u16 cid,
                                 const hcpp::u8* payload,
                                 hcpp::size_t len) noexcept;

        // Build a connection request signaling packet.
        hcpp::size_t build_conn_request(hcpp::u8* out, hcpp::size_t cap,
                                        hcpp::u16 psm, hcpp::u16 src_cid,
                                        hcpp::u8 ident) noexcept;

        struct Parsed {
            hcpp::u16 cid;
            const hcpp::u8* payload;
            hcpp::size_t len;
        };
        bool parse_frame(const hcpp::u8* data, hcpp::size_t len,
                         Parsed& out) noexcept;
    }
}
