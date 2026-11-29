#include "kernel/usb/usbbt.h"

#include "kernel/bt/hci.h"
#include "kernel/serial.hpp"

namespace hype::usb::usbbt {
    namespace {
        HostDevice* bound = nullptr;
        hcpp::u8 evt_endpoint = 0;
        bool present = false;
    }

    bool bt_bind(HostDevice* dev, hcpp::u8 iface,
                 hcpp::u8 evt_ep, hcpp::u16 evt_mps, hcpp::u8 evt_interval,
                 hcpp::u8 acl_in_ep, hcpp::u8 acl_out_ep,
                 hcpp::u16 acl_mps) noexcept {
        if (dev == nullptr || evt_ep == 0) return false;
        (void)acl_in_ep; (void)acl_out_ep; (void)acl_mps;
        // HCI event pipe: interrupt-IN arm follows the HID pattern —
        // completions re-arm and feed bt_event_report().
        if (!host_intr_arm(dev, evt_ep, evt_mps, evt_interval)) {
            serial::write("usbbt arm=fail\r\n");
            return false;
        }
        (void)iface;
        bound = dev;
        evt_endpoint = evt_ep;
        present = true;
        serial::write("usbbt bind=ok\r\n");
        // Controller bring-up: HCI reset over EP0/transfer, then
        // read_bd_addr — the command path goes live with the bulk pipe.
        hcpp::u8 reset_cmd[4];
        const hcpp::size_t n = bt::hci::build_command(
            reset_cmd, sizeof(reset_cmd), bt::hci::op_reset, nullptr, 0);
        if (n != 0) bt_send_command(reset_cmd, n);
        return true;
    }

    bool bt_present() noexcept { return present; }

    bool bt_send_command(const hcpp::u8* data, hcpp::size_t len) noexcept {
        if (bound == nullptr || len == 0 || len > 255) return false;
        // USB HCI commands ride EP0 as class requests (bmRequestType
        // host-to-device class interface, bRequest 0) per spec. The
        // control transfer carries the full command packet in the data
        // stage — identity-mapped buffer required.
        static hcpp::u8 cmd_buf[260] __attribute__((aligned(64)));
        for (hcpp::size_t i = 0; i < len; ++i) cmd_buf[i] = data[i];
        const hcpp::u64 phys = reinterpret_cast<hcpp::u64>(cmd_buf);
        return host_control(bound, 0x20, 0, 0, 0,
                            static_cast<hcpp::u16>(len), phys, false);
    }

    void bt_event_report(HostDevice* dev, const volatile hcpp::u8* data,
                         hcpp::u32 len) noexcept {
        if (dev != bound || len < 2) return;
        // HCI events arrive with the 0x04 packet type stripped by the
        // USB transport — parse and route into the bt state machines.
        bt::hci::Event evt;
        hcpp::u8 copybuf[260];
        if (len > sizeof(copybuf)) return;
        for (hcpp::u32 i = 0; i < len; ++i) copybuf[i] = data[i];
        if (!bt::hci::parse_event(copybuf, len, evt)) return;
        serial::write("usbbt evt=");
        serial::write_dec32(evt.code);
        serial::write("\r\n");
    }

    void bt_acl_in(HostDevice* dev, const volatile hcpp::u8* data,
                   hcpp::u32 len) noexcept {
        (void)dev; (void)data; (void)len;
        // ACL RX: L2CAP reassembly lands with the bulk pipe plumbing.
    }
}
