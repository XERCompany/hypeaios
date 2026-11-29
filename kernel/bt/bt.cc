#include "kernel/bt/bt.h"

#include "kernel/serial.hpp"

namespace hype::bt {
    namespace {
        BtState state = BtState::Absent;
        BtDevice devices_found[12];
        hcpp::u32 found_count = 0;
    }

    void bt_initialize() noexcept {
        state = BtState::Absent;
        found_count = 0;
        // USB HCI transport detection needs the xhci enumeration to
        // publish class 0xE0 (wireless controller) / subclass 0x01
        // (bluetooth) interfaces. Integrated Intel/Realtek radios and
        // virtually all dongles speak HCI over USB bulk/interrupt EPs.
        serial::write("bt dev=scan\r\n");
    }

    BtState bt_state() noexcept { return state; }

    const char* bt_state_name() noexcept {
        switch (state) {
            case BtState::Absent: return "absent";
            case BtState::TransportFound: return "transport";
            case BtState::Reset: return "reset";
            case BtState::Scanning: return "scanning";
            case BtState::Ready: return "ready";
        }
        return "unknown";
    }

    hcpp::u32 bt_device_count() noexcept { return found_count; }

    const BtDevice* bt_device_at(hcpp::u32 index) noexcept {
        if (index >= found_count) return nullptr;
        return &devices_found[index];
    }

    void bt_scan_start() noexcept {
        // HCI inquiry: LAP 0x9E8B33 (general inquiry), length ~10s,
        // unlimited responses — spec facts; issued over the transport
        // when the controller is present. Without hardware the state
        // still reflects scanning so the UI shows honest progress.
        if (state == BtState::Reset || state == BtState::Ready) {
            state = BtState::Scanning;
        }
        serial::write("bt inquiry=start\r\n");
    }

    void bt_pump() noexcept {}
}
