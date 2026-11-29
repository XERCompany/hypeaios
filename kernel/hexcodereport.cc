#include "kernel/hexcodereport.h"

#include "kernel/cscreenutil.h"

namespace hype::hexcodereport {

    namespace {

        void hex8(hcpp::u8 v, char* out) noexcept {
            const char* digits = "0123456789abcdef";
            out[0] = digits[(v >> 4) & 0xF];
            out[1] = digits[v & 0xF];
        }

    }

    hcpp::u32 format_window(char* out, hcpp::u32 cap, hcpp::u64 address,
                            hcpp::u32 bytes) noexcept {
        if (bytes > 64) bytes = 64;
        hcpp::u32 pos = 0;
        const volatile hcpp::u8* mem =
            reinterpret_cast<const volatile hcpp::u8*>(
                static_cast<hcpp::size_t>(address));
        for (hcpp::u32 row = 0; row < bytes; row += 16) {
            char addrbuf[17];
            cscreenutil::hex64(address + row, addrbuf, sizeof(addrbuf), 16);
            for (hcpp::u32 i = 0; i < 16 && addrbuf[i]; ++i) {
                if (pos + 1 < cap) out[pos++] = addrbuf[i];
            }
            if (pos + 3 < cap) { out[pos++] = ' '; out[pos++] = ' '; }
            char ascii[17];
            hcpp::u32 col = 0;
            for (; col < 16 && row + col < bytes; ++col) {
                const hcpp::u8 b = mem[row + col];
                if (pos + 3 < cap) {
                    hex8(b, out + pos);
                    pos += 2;
                    out[pos++] = ' ';
                }
                ascii[col] = (b >= 32 && b < 127) ? static_cast<char>(b) : '.';
                if (col == 7 && pos + 1 < cap) {
                    out[pos++] = ' ';
                }
            }
            ascii[col] = '\0';
            for (hcpp::u32 pad = col; pad < 16; ++pad) {
                if (pos + 3 < cap) {
                    out[pos++] = ' ';
                    out[pos++] = ' ';
                    out[pos++] = ' ';
                }
            }
            if (pos + 1 < cap) out[pos++] = ' ';
            for (hcpp::u32 i = 0; ascii[i]; ++i) {
                if (pos + 1 < cap) out[pos++] = ascii[i];
            }
            if (pos + 1 < cap) out[pos++] = '\n';
        }
        if (pos < cap) out[pos] = '\0';
        return pos;
    }

}
