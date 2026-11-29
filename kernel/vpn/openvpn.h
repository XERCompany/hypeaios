#pragma once
#include "hcpp/types.hpp"
namespace hype::vpn {
    // openvpn client structural layer — see openvpn.cc for scope notes
    struct OvpnPacket {
        hcpp::u8 opcode = 0;
        hcpp::u8 key_id = 0;
        const hcpp::u8* payload = nullptr;
        hcpp::size_t len = 0;
        bool valid = false;
        hcpp::size_t payload_len() const noexcept { return len; }
    };
    hcpp::size_t ovpn_build_data_packet(hcpp::u8* out, hcpp::size_t cap,
                                        hcpp::u8 key_id,
                                        const hcpp::u8* ciphertext,
                                        hcpp::size_t clen) noexcept;
    hcpp::size_t ovpn_build_control_packet(hcpp::u8* out, hcpp::size_t cap,
                                           hcpp::u8 opcode, hcpp::u8 key_id,
                                           hcpp::u64 session_id,
                                           const hcpp::u8* payload,
                                           hcpp::size_t plen) noexcept;
    bool ovpn_parse_packet(const hcpp::u8* data, hcpp::size_t len,
                           OvpnPacket& out) noexcept;
    bool ovpn_selftest() noexcept;
}
