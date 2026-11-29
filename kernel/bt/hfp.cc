#include "hfp.h"
#include "kernel/serial.hpp"

// bluetooth hfp (hands-free profile) — at command channel over rfcomm.
// spec facts from the published hfp specification: service level
// connection established by AT command exchange (BRSF feature bitmap,
// CIND indicators, CMER event reporting, codec negotiation); calls
// signaled by +CIEV unsolicited results; audio over sco/esco links.

namespace hype::bt {
    hcpp::size_t hfp_at_build(hcpp::u8* out, hcpp::size_t cap,
                              const char* cmd) noexcept {
        // at commands terminated by \r — spec facts
        hcpp::size_t n = 0;
        while (cmd[n] && n + 2 < cap) { out[n] = static_cast<hcpp::u8>(cmd[n]); ++n; }
        if (n + 1 >= cap) return 0;
        out[n++] = '\r';
        return n;
    }
    bool hfp_parse_response(const hcpp::u8* data, hcpp::size_t len,
                            HfpResponse& out) noexcept {
        if (len < 2 || data == nullptr) return false;
        // responses cr-lf framed: \r\n<body>\r\n — find result code
        out.ok = false;
        out.error = false;
        out.unsolicited = false;
        out.body = data;
        out.len = len;
        for (hcpp::size_t i = 0; i + 1 < len; ++i) {
            if (data[i] == 'O' && data[i + 1] == 'K') out.ok = true;
            if (data[i] == 'E' && data[i + 1] == 'R') out.error = true;
            if (data[i] == '+' && data[i + 1] != 0) out.unsolicited = true;
        }
        out.valid = true;
        return true;
    }
    bool hfp_selftest() noexcept {
        hcpp::u8 buf[32];
        const hcpp::size_t n = hfp_at_build(buf, sizeof buf, "AT+BRSF=23");
        bool ok = n == 11 && buf[n - 1] == '\r';
        const hcpp::u8 resp[8] = {'\r','\n','O','K','\r','\n',0,0};
        HfpResponse r;
        ok = ok && hfp_parse_response(resp, 6, r) && r.ok && !r.error;
        serial::write(ok ? "hfp selftest=ok\r\n" : "hfp selftest=fail\r\n");
        return ok;
    }
}
