// Scan state machine: passive beacon collection + active probe.
// Parses beacon/probe-response frames into the network table the
// OOBE network step displays.

#include "kernel/serial.hpp"
#include "kernel/wifi/mac80211.h"
#include "kernel/wifi/wifi.h"

namespace hype::wifi {
    namespace {
        int cmp6(const hcpp::u8* a, const hcpp::u8* b) noexcept {
            for (int i = 0; i < 6; ++i)
                if (a[i] != b[i]) return a[i] - b[i];
            return 0;
        }
        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }

    }

    // Implemented in wifi.cc — the scan module feeds parsed networks
    // into the shared table there.
    void scan_add_network(const WifiNetwork& net) noexcept;
}

namespace hype::wifi {
    // Parse one received 802.11 frame; beacon/probe-response frames
    // contribute a network entry. Called by the driver RX path.
    void scan_feed_frame(const hcpp::u8* data, hcpp::size_t len,
                         hcpp::i8 rssi) noexcept {
        frame::Parsed p;
        if (!frame::parse(data, len, p)) return;
        if (p.type != frame::type_mgmt) return;
        if (p.subtype != frame::mgmt_beacon && p.subtype != frame::mgmt_probe_resp)
            return;
        // mgmt body: timestamp(8) beacon_interval(2) capability(2) then tags
        if (p.body_len < 12) return;
        const hcpp::u8* tags = p.body + 12;
        const hcpp::size_t tags_len = p.body_len - 12;

        WifiNetwork net{};
        copy(net.bssid, p.addr2, 6);
        net.rssi = rssi;
        net.security = 0;

        hcpp::size_t cursor = 0;
        const hcpp::u8* payload = nullptr;
        hcpp::u8 sz = frame::find_tag(tags, tags_len, frame::tag_ssid, cursor, payload);
        if (sz != 0 && payload != nullptr) {
            const hcpp::size_t take = sz < 32 ? sz : 32;
            for (hcpp::size_t i = 0; i < take; ++i)
                net.ssid[i] = static_cast<char>(payload[i]);
            net.ssid[take] = '\0';
        }
        cursor = 0;
        sz = frame::find_tag(tags, tags_len, frame::tag_channel, cursor, payload);
        if (sz != 0 && payload != nullptr) net.channel = payload[0];
        cursor = 0;
        sz = frame::find_tag(tags, tags_len, frame::tag_rsn, cursor, payload);
        if (sz != 0) net.security = 1;  // RSN present: WPA2+ (SAE detection later)

        scan_add_network(net);
    }
}
