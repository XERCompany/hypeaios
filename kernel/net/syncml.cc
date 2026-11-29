#include "syncml.h"
#include "kernel/serial.hpp"

// syncml (oma-ds lineage) — contacts/calendar sync per the published
// syncml specifications: xml-based protocol over obex/http, commands
// add/replace/delete/sync inside synchn envelope with syncml meta
// (message ids, session ids, status codes). v1 scope: envelope
// build/parse structural core — obex transport binding on top.

namespace hype::net {
    hcpp::size_t syncml_build_add(hcpp::u8* out, hcpp::size_t cap,
                                  hcpp::u8 msg_id, hcpp::u16 cmd_id,
                                  const char* target_uri,
                                  const hcpp::u8* data,
                                  hcpp::size_t dlen) noexcept {
        // minimal syncml add command — spec structure facts
        hcpp::size_t pos = 0;
        auto put = [&](const char* t) noexcept {
            while (*t && pos < cap) out[pos++] = static_cast<hcpp::u8>(*t++);
        };
        put("<Add><CmdID>");
        char num[8];
        int ni = 0;
        hcpp::u16 v = cmd_id;
        if (v == 0) num[ni++] = '0';
        while (v) { num[ni++] = static_cast<char>('0' + v % 10); v /= 10; }
        while (ni) out[pos++] = static_cast<hcpp::u8>(num[--ni]);
        put("</CmdID><Item><Target><LocURI>");
        if (target_uri) put(target_uri);
        put("</LocURI></Target><Data>");
        for (hcpp::size_t i = 0; i < dlen && pos < cap; ++i)
            out[pos++] = data[i];
        put("</Data></Item></Add>");
        return pos;
    }
    bool syncml_parse_status(const hcpp::u8* xml, hcpp::size_t len,
                             SyncmlStatus& out) noexcept {
        if (len < 10 || xml == nullptr) return false;
        // scan for <Status> containing <Data>code</Data> — spec facts
        for (hcpp::size_t i = 0; i + 8 < len; ++i) {
            if (xml[i] == '<' && xml[i+1] == 'D' && xml[i+2] == 'a') {
                hcpp::size_t j = i;
                while (j < len && xml[j] != '>') ++j;
                if (j + 3 >= len) break;
                int code = 0;
                ++j;
                while (j < len && xml[j] >= '0' && xml[j] <= '9') {
                    code = code * 10 + (xml[j] - '0');
                    ++j;
                }
                if (code >= 100 && code < 600) {
                    out.code = static_cast<hcpp::u16>(code);
                    out.valid = true;
                    return true;
                }
            }
        }
        return false;
    }
    bool syncml_selftest() noexcept {
        hcpp::u8 buf[256];
        const hcpp::u8 payload[4] = {'B','E','G','N'};
        const hcpp::size_t n = syncml_build_add(buf, sizeof buf, 1, 5,
                                                "./contacts/1.vcf",
                                                payload, 4);
        bool ok = n > 20;
        const char* resp = "<Status><Data>200</Data></Status>";
        SyncmlStatus st;
        ok = ok && syncml_parse_status(
            reinterpret_cast<const hcpp::u8*>(resp), 33, st) &&
            st.valid && st.code == 200;
        serial::write(ok ? "syncml selftest=ok\r\n" :
                           "syncml selftest=fail\r\n");
        return ok;
    }
}
