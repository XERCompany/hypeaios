#pragma once

#include "hcpp/types.hpp"

namespace hype::wifi {

    // 802.11 frame codec — the mac80211-equivalent layer. Real frame
    // layout per IEEE 802.11-2020: frame control (2), duration (2),
    // addr1/2/3 (18), seq ctrl (2), then body. Management subtypes
    // carry fixed fields + tagged information elements.
    namespace frame {
        constexpr hcpp::u8 type_mgmt = 0;
        constexpr hcpp::u8 type_ctrl = 1;
        constexpr hcpp::u8 type_data = 2;

        constexpr hcpp::u8 mgmt_assoc_req = 0x00;
        constexpr hcpp::u8 mgmt_assoc_resp = 0x01;
        constexpr hcpp::u8 mgmt_probe_req = 0x04;
        constexpr hcpp::u8 mgmt_probe_resp = 0x05;
        constexpr hcpp::u8 mgmt_beacon = 0x08;
        constexpr hcpp::u8 mgmt_disassoc = 0x0A;
        constexpr hcpp::u8 mgmt_auth = 0x0B;
        constexpr hcpp::u8 mgmt_deauth = 0x0C;

        constexpr hcpp::u8 tag_ssid = 0;
        constexpr hcpp::u8 tag_rates = 1;
        constexpr hcpp::u8 tag_channel = 3;
        constexpr hcpp::u8 tag_rsn = 48;

        struct Parsed {
            hcpp::u8 type;
            hcpp::u8 subtype;
            hcpp::u8 addr1[6];
            hcpp::u8 addr2[6];
            hcpp::u8 addr3[6];
            const hcpp::u8* body;
            hcpp::size_t body_len;
        };

        // Parse an 802.11 frame header. Returns false when truncated.
        bool parse(const hcpp::u8* data, hcpp::size_t len, Parsed& out) noexcept;

        // Extract a tagged information element from a management body;
        // returns payload length or 0 when absent. `cursor` walks the
        // tags — pass 0 to start, the updated value to continue.
        hcpp::u8 find_tag(const hcpp::u8* body, hcpp::size_t len,
                          hcpp::u8 tag, hcpp::size_t& cursor,
                          const hcpp::u8*& payload) noexcept;

        // Build a probe request broadcast for `ssid` (empty = wildcard).
        hcpp::size_t build_probe_request(hcpp::u8* out, hcpp::size_t cap,
                                         const hcpp::u8* src_mac,
                                         const char* ssid) noexcept;

        // Build an open-system authentication frame.
        hcpp::size_t build_auth(hcpp::u8* out, hcpp::size_t cap,
                                const hcpp::u8* src_mac,
                                const hcpp::u8* bssid) noexcept;

        // Build an association request.
        hcpp::size_t build_assoc_request(hcpp::u8* out, hcpp::size_t cap,
                                         const hcpp::u8* src_mac,
                                         const hcpp::u8* bssid,
                                         const char* ssid) noexcept;
    }
}
