#include "ikev2.h"
#include "kernel/serial.hpp"

// ikev2 client structural layer — rfc 7296 facts: exchanges
// ike_sa_init/ike_auth/create_child_sa, payloads chained with
// next-payload types (sa 33, ke 34, ni 40, v 43, notify 41,
// id 35/36, auth 39, cp 45, tsi/tsr 44, sk encrypted 46). udp
// ports 500/4500 with non-esp marker prefix on natted transport.
// v1 scope: header/payload framing and sa_init assembly — the
// crypto (dh key establishment, skb auth) binds to existing
// crypto primitives in the depth iteration per vpn plan.

namespace hype::vpn {
    hcpp::size_t ike_build_header(hcpp::u8* out, hcpp::size_t cap,
                                  const IkeHeader& h) noexcept {
        if (cap < 28) return 0;
        for (int i = 0; i < 8; ++i) {
            out[i] = static_cast<hcpp::u8>(h.spi_i >> (56 - i * 8));
            out[8 + i] = static_cast<hcpp::u8>(h.spi_r >> (56 - i * 8));
        }
        out[16] = h.next_payload;
        out[17] = 0x20;  // version 2.0 — spec fact
        out[18] = h.exchange;
        out[19] = h.flags;
        for (int i = 0; i < 4; ++i) {
            out[20 + i] = static_cast<hcpp::u8>(h.msgid >> (24 - i * 8));
            out[24 + i] = static_cast<hcpp::u8>(h.length >> (24 - i * 8));
        }
        return 28;
    }
    hcpp::size_t ike_append_payload(hcpp::u8* out, hcpp::size_t cap,
                                    hcpp::size_t pos,
                                    hcpp::u8 next_payload, bool critical,
                                    const hcpp::u8* data, hcpp::size_t len) noexcept {
        // generic payload header: next(1) critical(1) length(2) — facts
        if (cap < pos + 4 + len) return 0;
        hcpp::u16 plen = static_cast<hcpp::u16>(4 + len);
        out[pos] = next_payload;
        out[pos + 1] = critical ? 0x80 : 0;
        out[pos + 2] = static_cast<hcpp::u8>(plen >> 8);
        out[pos + 3] = static_cast<hcpp::u8>(plen);
        for (hcpp::size_t i = 0; i < len; ++i) out[pos + 4 + i] = data[i];
        return pos + 4 + len;
    }
    bool ike_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          IkeHeader& out) noexcept {
        if (len < 28 || data == nullptr) return false;
        out.spi_i = out.spi_r = 0;
        for (int i = 0; i < 8; ++i) {
            out.spi_i = (out.spi_i << 8) | data[i];
            out.spi_r = (out.spi_r << 8) | data[8 + i];
        }
        out.next_payload = data[16];
        out.exchange = data[18];
        out.flags = data[19];
        out.msgid = out.length = 0;
        for (int i = 0; i < 4; ++i) {
            out.msgid = (out.msgid << 8) | data[20 + i];
            out.length = (out.length << 8) | data[24 + i];
        }
        out.valid = (data[17] >> 4) == 2;
        return true;
    }
    bool ike_selftest() noexcept {
        hcpp::u8 buf[128];
        IkeHeader h{};
        h.spi_i = 0x1122334455667788;
        h.exchange = 34;  // ike_sa_init — spec fact
        h.flags = 0x08;   // initiator flag
        hcpp::size_t pos = ike_build_header(buf, sizeof buf, h);
        const hcpp::u8 ni[4] = {1, 2, 3, 4};
        pos = ike_append_payload(buf, sizeof buf, pos, 0, false, ni, 4);
        IkeHeader p;
        bool ok = pos == 36 && ike_parse_header(buf, pos, p) && p.valid &&
                  p.spi_i == h.spi_i && p.exchange == 34;
        serial::write(ok ? "ikev2 selftest=ok\r\n" :
                           "ikev2 selftest=fail\r\n");
        return ok;
    }
}
