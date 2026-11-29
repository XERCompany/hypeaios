// Connection state machine: the supplicant logic that walks
// scan -> open-auth -> assoc -> WPA 4-way -> secured. Hardware
// TX/RX hooks are injected by the device driver; the logic here is
// pure 802.11 state handling and unit-testable with crafted frames.

#include "kernel/serial.hpp"
#include "kernel/wifi/mac80211.h"
#include "kernel/wifi/wifi.h"
#include "kernel/wifi/wpa.h"

namespace hype::wifi {
    namespace {
        enum class ConnPhase : hcpp::u8 {
            Idle = 0,
            Authenticating,
            Associating,
            Handshake,
            Secured,
            Failed,
        };

        ConnPhase phase = ConnPhase::Idle;
        WpaHandshake handshake;
        hcpp::u8 our_mac[6] = {};
        hcpp::u8 target_bssid[6] = {};
        char target_ssid[33] = {};
        hcpp::u32 phase_ticks = 0;

        // TX hook: driver installs this; null until silicon bound.
        bool (*tx_hook)(const hcpp::u8* frame, hcpp::size_t len) noexcept = nullptr;

        bool tx(const hcpp::u8* frame, hcpp::size_t len) noexcept {
            if (tx_hook == nullptr) return false;
            return tx_hook(frame, len);
        }

        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }

        void set_phase(ConnPhase next) noexcept {
            phase = next;
            phase_ticks = 0;
            serial::write("wifi conn phase=");
            serial::write_dec32(static_cast<hcpp::u32>(next));
            serial::write("\r\n");
        }
    }

    // Driver-facing: install the TX hook + our mac once bound.
    void conn_bind(bool (*tx)(const hcpp::u8*, hcpp::size_t) noexcept,
                   const hcpp::u8* mac) noexcept {
        tx_hook = tx;
        copy(our_mac, mac, 6);
    }

    // Kick off a connection to a scanned network.
    void conn_start(const WifiNetwork& net, const char* passphrase) noexcept {
        copy(target_bssid, net.bssid, 6);
        hcpp::size_t i = 0;
        while (net.ssid[i] != '\0' && i < 32) {
            target_ssid[i] = net.ssid[i];
            ++i;
        }
        target_ssid[i] = '\0';
        if (net.security != 0 && passphrase != nullptr) {
            wpa_derive_pmk(handshake, passphrase, target_ssid);
        }
        wpa_begin(handshake, target_bssid, our_mac);
        // send open-system auth
        hcpp::u8 frame_buf[64];
        const hcpp::size_t n =
            frame::build_auth(frame_buf, sizeof(frame_buf), our_mac, target_bssid);
        if (n != 0 && tx(frame_buf, n)) set_phase(ConnPhase::Authenticating);
        else set_phase(ConnPhase::Failed);
    }

    // Feed one received management frame into the machine.
    void conn_feed_mgmt(const hcpp::u8* data, hcpp::size_t len) noexcept {
        frame::Parsed p;
        if (!frame::parse(data, len, p) || p.type != frame::type_mgmt) return;
        hcpp::u8 buf[256];
        switch (phase) {
            case ConnPhase::Authenticating:
                if (p.subtype != frame::mgmt_auth || p.body_len < 6) return;
                // auth seq 2 + status 0 = success
                if (p.body[2] == 2 && p.body[4] == 0 && p.body[5] == 0) {
                    const hcpp::size_t n = frame::build_assoc_request(
                        buf, sizeof(buf), our_mac, target_bssid, target_ssid);
                    if (n != 0 && tx(buf, n)) set_phase(ConnPhase::Associating);
                } else {
                    set_phase(ConnPhase::Failed);
                }
                break;
            case ConnPhase::Associating:
                if (p.subtype != frame::mgmt_assoc_resp || p.body_len < 6) return;
                // capability(2) status(2) aid(2)
                if (p.body[2] == 0 && p.body[3] == 0) {
                    set_phase(ConnPhase::Handshake);
                } else {
                    set_phase(ConnPhase::Failed);
                }
                break;
            default:
                break;
        }
    }

    // Feed one EAPOL frame (802.1X) into the handshake machine.
    void conn_feed_eapol(const hcpp::u8* data, hcpp::size_t len) noexcept {
        if (phase != ConnPhase::Handshake) return;
        hcpp::u8 out[512];
        if (wpa_handle_m1(handshake, data, len)) {
            const hcpp::size_t n = wpa_build_m2(handshake, out, sizeof(out));
            if (n != 0) tx(out, n);
            return;
        }
        if (wpa_handle_m3(handshake, data, len)) {
            const hcpp::size_t n = wpa_build_m4(handshake, out, sizeof(out));
            if (n != 0) {
                tx(out, n);
                set_phase(ConnPhase::Secured);
                serial::write("wifi secured=ok\r\n");
            }
        }
    }

    // Timeout ticking from wifi_pump: auth/assoc retries after ~2s.
    void conn_tick() noexcept {
        ++phase_ticks;
        if (phase_ticks < 200) return;  // ~2s at 100Hz
        if (phase == ConnPhase::Authenticating ||
            phase == ConnPhase::Associating || phase == ConnPhase::Handshake) {
            set_phase(ConnPhase::Failed);
        }
    }

    bool conn_secured() noexcept { return phase == ConnPhase::Secured; }
}
