#include "bnep.h"
#include "kernel/serial.hpp"

// bluetooth pan/bnep — ethernet over bluetooth. spec facts from the
// published bnep specification: l2cap psm 0x0F, bnep control byte
// (type+extension flag) then type-specific payload; ethernet frames
// carried in compressed form — type 0x00 general ethernet with
// optional dst/src address compression headers. v1 scope: frame
// pack/parse for general ethernet + setup connection control.

namespace hype::bt {
    hcpp::size_t bnep_build_frame(hcpp::u8* out, hcpp::size_t cap,
                                  const hcpp::u8* eth_frame,
                                  hcpp::size_t eth_len) noexcept {
        // general ethernet type 0x00, extension bit clear, then full
        // dst+src addresses already inside the ethernet frame — spec
        // compression v1 sends them in-line (no compression)
        if (cap < 1 + eth_len) return 0;
        out[0] = 0x00;
        for (hcpp::size_t i = 0; i < eth_len; ++i) out[1 + i] = eth_frame[i];
        return 1 + eth_len;
    }
    bool bnep_parse_frame(const hcpp::u8* data, hcpp::size_t len,
                          BnepFrame& out) noexcept {
        if (len < 2 || data == nullptr) return false;
        const hcpp::u8 ctrl = data[0];
        out.type = ctrl & 0x7F;
        out.has_extension = (ctrl & 0x80) != 0;
        if (out.type == 0x00) {  // general ethernet — spec facts
            if (len < 15) return false;
            out.payload = data + 1;
            out.len = len - 1;
            out.valid = true;
            return true;
        }
        if (out.type == 0x01) {  // control
            out.ctrl_type = data[1];
            out.payload = data + 2;
            out.len = len - 2;
            out.valid = true;
            return true;
        }
        return false;
    }
    bool bnep_selftest() noexcept {
        hcpp::u8 eth[16] = {0xAA,0xBB,0xCC,1,2,3, 4,5,6,7,8,9, 0x08,0x00, 9,9};
        hcpp::u8 buf[32];
        const hcpp::size_t n = bnep_build_frame(buf, sizeof buf, eth, sizeof eth);
        BnepFrame f;
        bool ok = n == 17 && bnep_parse_frame(buf, n, f) && f.valid &&
                  f.type == 0 && f.len == 16 && f.payload[0] == 0xAA;
        serial::write(ok ? "bnep selftest=ok\r\n" : "bnep selftest=fail\r\n");
        return ok;
    }
}
