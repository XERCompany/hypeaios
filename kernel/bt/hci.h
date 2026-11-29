#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // HCI command/event layer (Bluetooth Core Spec Vol 4 Part E).
    // Packets over USB: commands type 0x01, ACL data 0x02, events 0x04.
    namespace hci {
        // opcodes are OGF<<10 | OCF
        constexpr hcpp::u16 op_reset = 0x0C03;
        constexpr hcpp::u16 op_inquiry = 0x0401;
        constexpr hcpp::u16 op_inquiry_cancel = 0x0402;
        constexpr hcpp::u16 op_create_connection = 0x0405;
        constexpr hcpp::u16 op_disconnect = 0x0406;
        constexpr hcpp::u16 op_accept_connection = 0x0409;
        constexpr hcpp::u16 op_pin_code_reply = 0x040D;
        constexpr hcpp::u16 op_read_local_name = 0x0C14;
        constexpr hcpp::u16 op_write_scan_enable = 0x0C1A;
        constexpr hcpp::u16 op_read_bd_addr = 0x0C09;
        constexpr hcpp::u16 op_io_capability_reply = 0x042B;
        constexpr hcpp::u16 op_user_confirm_reply = 0x042C;

        constexpr hcpp::u8 evt_inquiry_complete = 0x01;
        constexpr hcpp::u8 evt_inquiry_result = 0x02;
        constexpr hcpp::u8 evt_connection_complete = 0x03;
        constexpr hcpp::u8 evt_disconnection_complete = 0x05;
        constexpr hcpp::u8 evt_command_complete = 0x0E;
        constexpr hcpp::u8 evt_command_status = 0x0F;
        constexpr hcpp::u8 evt_pin_code_request = 0x16;
        constexpr hcpp::u8 evt_io_capability_request = 0x31;
        constexpr hcpp::u8 evt_user_confirmation_request = 0x33;
        constexpr hcpp::u8 evt_simple_pairing_complete = 0x36;

        // Build an HCI command packet into out (type byte + 3-byte
        // header + params). Returns total length.
        hcpp::size_t build_command(hcpp::u8* out, hcpp::size_t cap,
                                   hcpp::u16 opcode,
                                   const hcpp::u8* params,
                                   hcpp::u8 param_len) noexcept;

        struct Event {
            hcpp::u8 code;
            const hcpp::u8* params;
            hcpp::u8 param_len;
        };
        // Parse one event packet (already stripped of the 0x04 type).
        bool parse_event(const hcpp::u8* data, hcpp::size_t len,
                         Event& out) noexcept;
    }
}
