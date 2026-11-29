#pragma once

#include "hcpp/types.hpp"
#include "kernel/usb/xhci_host.h"

namespace hype::usb::usbbt {

    // USB Bluetooth HCI transport (class 0xE0 wireless controller /
    // subclass 0x01 bluetooth / protocol 0x01). Virtually every
    // bluetooth dongle and the integrated Intel/Realtek radios speak
    // HCI over USB: interrupt-IN carries HCI events, bulk-IN/OUT the
    // ACL data, bulk-OUT also carries HCI commands per the USB HCI
    // spec (commands can also go over EP0).
    //
    // bt_bind() arms the pipes and feeds events/ACL into kernel/bt.
    bool bt_bind(HostDevice* dev, hcpp::u8 iface,
                 hcpp::u8 evt_ep, hcpp::u16 evt_mps, hcpp::u8 evt_interval,
                 hcpp::u8 acl_in_ep, hcpp::u8 acl_out_ep,
                 hcpp::u16 acl_mps) noexcept;

    bool bt_present() noexcept;

    // Send one HCI command packet (blocking; bounded).
    bool bt_send_command(const hcpp::u8* data, hcpp::size_t len) noexcept;

    // Poll hooks called from xhci transfer events.
    void bt_event_report(HostDevice* dev, const volatile hcpp::u8* data,
                         hcpp::u32 len) noexcept;
    void bt_acl_in(HostDevice* dev, const volatile hcpp::u8* data,
                   hcpp::u32 len) noexcept;
}
