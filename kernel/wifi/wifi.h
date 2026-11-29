#pragma once

#include "hcpp/types.hpp"

namespace hype::wifi {

    // WiFi subsystem (user directive: full detailed implementation
    // following the research in docs/wifi-bluetooth-ram-plan.md).
    // Architecture follows the Linux cfg80211/mac80211 split, rewritten
    // for HypeAI:
    //   wifi.cc    — PCI detection, firmware loading, device lifecycle
    //   mac80211.cc— 802.11 frame codec: build/parse mgmt/auth/assoc/data
    //   wpa.cc     — WPA2-PSK 4-way handshake, SAE (WPA3) later
    //   scan.cc    — scan state machine, SSID table for the OOBE/UI
    //
    // First hardware target: Intel AX200/AX210 (iwlwifi family, the
    // dominant laptop silicon). Realtek 8852 and MediaTek mt7921 after.

    enum class WifiState : hcpp::u8 {
        Absent = 0,     // no supported PCI device
        Detected,       // PCI device found, driver not yet bound
        FirmwareLoaded, // firmware blob loaded to the device
        Idle,           // device up, not associated
        Scanning,
        Authenticating,
        Associating,
        Associated,     // L2 link up — frames flow through NetDev
        Secured,        // WPA handshake done, keys installed
    };

    struct WifiNetwork {
        char ssid[33];
        hcpp::u8 bssid[6];
        hcpp::u8 channel;
        hcpp::i8 rssi;
        hcpp::u8 security; // 0=open 1=wpa2-psk 2=wpa3-sae
    };

    void wifi_initialize() noexcept;
    WifiState wifi_state() noexcept;
    const char* wifi_state_name() noexcept;

    // Scan results table (filled by the scan state machine).
    hcpp::u32 wifi_network_count() noexcept;
    const WifiNetwork* wifi_network_at(hcpp::u32 index) noexcept;

    // Begin connecting to a network by index with a passphrase
    // (empty for open networks).
    bool wifi_connect(hcpp::u32 index, const char* passphrase) noexcept;

    // Pump: called from the kernel main loop; advances the state
    // machines (scan/auth/assoc/handshake timeouts).
    void wifi_pump() noexcept;

    // Trigger a scan cycle (structural: transitions to Scanning when
    // the device is up; the OOBE scan step calls it on entry).
    void wifi_scan_start() noexcept;
}
