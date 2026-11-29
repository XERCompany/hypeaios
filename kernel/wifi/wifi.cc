#include "kernel/wifi/wifi.h"

#include "kernel/pci/pci.h"
#include "kernel/serial.hpp"
#include "kernel/wifi/mac80211.h"

namespace hype::wifi {
    namespace {
        WifiState state = WifiState::Absent;
        const pci::PciDevice* device = nullptr;
        char device_name[24] = {};
        WifiNetwork networks[16];
        hcpp::u32 network_count = 0;

        // Known wireless PCI IDs — the detection table grows per family.
        // class 0x02 (network) subclass 0x80 (wireless) catches generic
        // wireless controllers; the vendor/device pairs identify the
        // exact silicon for the driver binding.
        struct KnownId {
            hcpp::u16 vendor;
            hcpp::u16 device;
            const char* name;
        };
        constexpr KnownId known[] = {
            // Intel AX200/AX201/AX210/BE200 (iwlwifi family)
            {0x8086, 0x2723, "intel-ax200"},
            {0x8086, 0x02F0, "intel-ax201"},
            {0x8086, 0x06F0, "intel-ax201-hr"},
            {0x8086, 0x2725, "intel-ax210"},
            {0x8086, 0x51F0, "intel-ax211"},
            {0x8086, 0x272B, "intel-be200"},
            // Realtek RTL8852/8821/8851
            {0x10EC, 0x8852, "realtek-rtl8852"},
            {0x10EC, 0xB852, "realtek-rtl8852be"},
            {0x10EC, 0x8821, "realtek-rtl8821ce"},
            // MediaTek MT7921/MT7922
            {0x14C3, 0x7961, "mediatek-mt7921"},
            {0x14C3, 0x7922, "mediatek-mt7922"},
            // Qualcomm Atheros
            {0x168C, 0x003E, "qcom-ath10k-qca6174"},
            {0x168C, 0x0046, "qcom-ath11k-qca6390"},
        };

        bool is_wireless_class(const pci::PciDevice& d) noexcept {
            return d.class_code == 0x02 && d.subclass == 0x80;
        }

        const KnownId* identify(const pci::PciDevice& d) noexcept {
            for (const auto& k : known) {
                if (k.vendor == d.vendor_id && k.device == d.device_id) return &k;
            }
            return nullptr;
        }

        void copy_str(char* dst, const char* src, hcpp::size_t cap) noexcept {
            hcpp::size_t i = 0;
            while (src[i] != '\0' && i + 1 < cap) { dst[i] = src[i]; ++i; }
            dst[i] = '\0';
        }
    }

    void wifi_initialize() noexcept {
        state = WifiState::Absent;
        network_count = 0;
        // Scan PCI devices for a wireless network controller.
        for (hcpp::size_t i = 0; i < pci::device_count(); ++i) {
            const pci::PciDevice& d = pci::devices()[i];
            if (!is_wireless_class(d) && identify(d) == nullptr) continue;
            device = &d;
            const KnownId* k = identify(d);
            if (k != nullptr) {
                copy_str(device_name, k->name, sizeof(device_name));
            } else {
                copy_str(device_name, "wireless-generic", sizeof(device_name));
            }
            state = WifiState::Detected;
            serial::write("wifi dev=");
            serial::write(device_name);
            serial::write("\r\n");
            break;
        }
        if (state == WifiState::Absent) {
            serial::write("wifi dev=absent\r\n");
        }
    }

    void scan_add_network(const WifiNetwork& net) noexcept {
        // dedupe by BSSID; refresh rssi/channel on repeat sightings
        for (hcpp::u32 i = 0; i < network_count; ++i) {
            bool same = true;
            for (int b = 0; b < 6; ++b)
                if (networks[i].bssid[b] != net.bssid[b]) { same = false; break; }
            if (same) {
                networks[i].rssi = net.rssi;
                networks[i].channel = net.channel;
                networks[i].security = net.security;
                return;
            }
        }
        if (network_count < 16) {
            networks[network_count++] = net;
            serial::write("wifi ssid=");
            serial::write(net.ssid);
            serial::write("\r\n");
        }
    }

    WifiState wifi_state() noexcept { return state; }

    const char* wifi_state_name() noexcept {
        switch (state) {
            case WifiState::Absent: return "absent";
            case WifiState::Detected: return "detected";
            case WifiState::FirmwareLoaded: return "firmware";
            case WifiState::Idle: return "idle";
            case WifiState::Scanning: return "scanning";
            case WifiState::Authenticating: return "authenticating";
            case WifiState::Associating: return "associating";
            case WifiState::Associated: return "associated";
            case WifiState::Secured: return "secured";
        }
        return "unknown";
    }

    hcpp::u32 wifi_network_count() noexcept { return network_count; }

    const WifiNetwork* wifi_network_at(hcpp::u32 index) noexcept {
        if (index >= network_count) return nullptr;
        return &networks[index];
    }

    bool wifi_connect(hcpp::u32 index, const char* passphrase) noexcept {
        if (index >= network_count) return false;
        (void)passphrase;
        // Connection path (scan result -> auth -> assoc -> WPA) needs the
        // device driver: firmware load + ring setup per silicon family.
        // The mac80211 frame codec is in place for the state machine.
        return false;
    }

    void wifi_scan_start() noexcept {
        if (state == WifiState::Idle || state == WifiState::FirmwareLoaded) {
            state = WifiState::Scanning;
        }
        serial::write("wifi scan=start\r\n");
    }

    void wifi_pump() noexcept {
        // State-machine timeouts land here as the drivers come online.
    }
}
