#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // AVDTP (Audio/Video Distribution Transport Protocol) — the control
    // plane of A2DP: discover endpoints, negotiate capabilities (SBC
    // config), open/start the media stream. Runs over L2CAP PSM 0x19.
    namespace avdtp {
        // message types (bits 4-5 of first header octet)
        constexpr hcpp::u8 msg_command = 0;
        constexpr hcpp::u8 msg_accept = 2;
        constexpr hcpp::u8 msg_reject = 3;

        // signal identifiers
        constexpr hcpp::u8 sig_discover = 0x01;
        constexpr hcpp::u8 sig_get_capabilities = 0x02;
        constexpr hcpp::u8 sig_set_configuration = 0x03;
        constexpr hcpp::u8 sig_open = 0x06;
        constexpr hcpp::u8 sig_start = 0x07;
        constexpr hcpp::u8 sig_close = 0x08;
        constexpr hcpp::u8 sig_suspend = 0x09;

        // service capabilities
        constexpr hcpp::u8 cap_media_transport = 0x01;
        constexpr hcpp::u8 cap_media_codec = 0x07;

        // codec ids
        constexpr hcpp::u8 codec_sbc = 0x00;

        // Build a single-signal AVDTP packet (no fragmentation).
        // label = transaction label (caller increments).
        hcpp::size_t build_command(hcpp::u8* out, hcpp::size_t cap,
                                   hcpp::u8 label, hcpp::u8 signal,
                                   const hcpp::u8* params,
                                   hcpp::size_t param_len) noexcept;

        struct Parsed {
            hcpp::u8 label;
            hcpp::u8 msg_type;
            hcpp::u8 signal;
            const hcpp::u8* params;
            hcpp::size_t param_len;
        };
        bool parse(const hcpp::u8* data, hcpp::size_t len,
                   Parsed& out) noexcept;

        // SBC capability blob for set-configuration: 44.1kHz joint
        // stereo, 16 blocks, 8 subbands, loudness, bitpool 2..53.
        void build_sbc_capability(hcpp::u8* out) noexcept;
    }
}
