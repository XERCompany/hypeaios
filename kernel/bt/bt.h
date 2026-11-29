#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // Bluetooth subsystem (user directive alongside WiFi). Core Spec 5.x
    // layering, self-written:
    //   bt.cc   — transport detection (USB HCI first: most dongles and
    //             Intel/Realtek integrated radios expose USB HCI)
    //   hci.cc  — command/event layer: reset, inquiry, connect, pairing
    //   l2cap.cc— channel mux over ACL data
    //   a2dp.cc — A2DP source with SBC codec: the OOBE "Bluetooth Audio
    //             Output" path feeding AudioDevice buffers to headphones

    enum class BtState : hcpp::u8 {
        Absent = 0,
        TransportFound,  // HCI transport detected (usb/uart)
        Reset,           // controller reset, ready for commands
        Scanning,        // inquiry in progress
        Ready,
    };

    struct BtDevice {
        char name[32];
        hcpp::u8 addr[6];    // BD_ADDR
        hcpp::u32 class_of_device;
        bool paired;
    };

    void bt_initialize() noexcept;
    BtState bt_state() noexcept;
    const char* bt_state_name() noexcept;
    hcpp::u32 bt_device_count() noexcept;
    const BtDevice* bt_device_at(hcpp::u32 index) noexcept;
    void bt_pump() noexcept;

    // Start an inquiry scan (HCI inquiry command over the transport
    // when a controller is present; structural state transition
    // otherwise). Called automatically by the OOBE scan step.
    void bt_scan_start() noexcept;
}
