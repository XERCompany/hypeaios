#include "openvpn.h"
#include "kernel/serial.hpp"

// openvpn client — tls control channel + data channel per the
// published openvpn protocol documentation: tls session carries
// key negotiation (key method 2: random keys both directions,
// pushed options cipher/auth), data channel packets carry 1-byte
// opcode/keyid (opcodes: p_data 6, p_control 4-8) then encrypted
// payloads with per-packet hmac + iv. dependencies: tls.cc client
// exists in tree. v1 scope: packet structural layer + key method
// framing — crypto binding to tls session keys is the depth
// iteration documented in the vpn plan.

namespace hype::vpn {
    hcpp::size_t ovpn_build_data_packet(hcpp::u8* out, hcpp::size_t cap,
                                        hcpp::u8 key_id,
                                        const hcpp::u8* ciphertext,
                                        hcpp::size_t clen) noexcept {
        // p_data_v1: opcode 6 in top 5 bits + key id low 3 — facts
        if (cap < 1 + clen) return 0;
        out[0] = static_cast<hcpp::u8>((6 << 3) | (key_id & 7));
        for (hcpp::size_t i = 0; i < clen; ++i) out[1 + i] = ciphertext[i];
        return 1 + clen;
    }
    hcpp::size_t ovpn_build_control_packet(hcpp::u8* out, hcpp::size_t cap,
                                           hcpp::u8 opcode, hcpp::u8 key_id,
                                           hcpp::u64 session_id,
                                           const hcpp::u8* payload,
                                           hcpp::size_t plen) noexcept {
        // control: opcode/keyid byte + session id 8 bytes + payload
        if (cap < 9 + plen) return 0;
        out[0] = static_cast<hcpp::u8>((opcode << 3) | (key_id & 7));
        for (int i = 0; i < 8; ++i)
            out[1 + i] = static_cast<hcpp::u8>(session_id >> (56 - i * 8));
        for (hcpp::size_t i = 0; i < plen; ++i) out[9 + i] = payload[i];
        return 9 + plen;
    }
    bool ovpn_parse_packet(const hcpp::u8* data, hcpp::size_t len,
                           OvpnPacket& out) noexcept {
        if (len < 1 || data == nullptr) return false;
        out.opcode = data[0] >> 3;
        out.key_id = data[0] & 7;
        out.payload = data + 1;
        out.len = len - 1;
        out.valid = out.opcode >= 1 && out.opcode <= 8;
        return true;
    }
    bool ovpn_selftest() noexcept {
        hcpp::u8 buf[64];
        const hcpp::u8 ct[4] = {9, 9, 9, 9};
        hcpp::size_t n = ovpn_build_data_packet(buf, sizeof buf, 0, ct, 4);
        OvpnPacket p;
        bool ok = n == 5 && ovpn_parse_packet(buf, n, p) &&
                  p.opcode == 6 && p.payload_len() == 4;
        n = ovpn_build_control_packet(buf, sizeof buf, 4, 1,
                                      0x0102030405060708, ct, 2);
        ok = ok && n == 11 && ovpn_parse_packet(buf, n, p) &&
             p.opcode == 4 && p.key_id == 1;
        serial::write(ok ? "ovpn selftest=ok\r\n" :
                           "ovpn selftest=fail\r\n");
        return ok;
    }
}
