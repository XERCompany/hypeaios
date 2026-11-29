#include "kernel/cscreenutil.h"

namespace hype::cscreenutil {

    char* hex64(hcpp::u64 value, char* out, hcpp::size_t cap,
                hcpp::u8 digits) noexcept {
        if (cap == 0) return out;
        hcpp::size_t pos = 0;
        for (hcpp::u8 i = 0; i < digits; ++i) {
            const hcpp::u8 nibble =
                static_cast<hcpp::u8>((value >> ((digits - 1 - i) * 4)) & 0xF);
            const char c = nibble < 10 ? static_cast<char>('0' + nibble)
                                       : static_cast<char>('a' + nibble - 10);
            if (pos + 1 < cap) out[pos++] = c;
        }
        out[pos] = '\0';
        return out;
    }

    char* dec32(hcpp::u32 value, char* out, hcpp::size_t cap) noexcept {
        if (cap == 0) return out;
        char tmp[12];
        hcpp::size_t n = 0;
        do {
            tmp[n++] = static_cast<char>('0' + value % 10);
            value /= 10;
        } while (value != 0 && n < sizeof(tmp));
        hcpp::size_t pos = 0;
        while (n != 0 && pos + 1 < cap) {
            out[pos++] = tmp[--n];
        }
        out[pos] = '\0';
        return out;
    }

    char* copy(char* out, hcpp::size_t cap, const char* src) noexcept {
        if (cap == 0) return out;
        hcpp::size_t pos = 0;
        while (src[pos] != '\0' && pos + 1 < cap) {
            out[pos] = src[pos];
            ++pos;
        }
        out[pos] = '\0';
        return out;
    }

    hcpp::size_t len(const char* s) noexcept {
        hcpp::size_t n = 0;
        while (s[n] != '\0') ++n;
        return n;
    }

}
