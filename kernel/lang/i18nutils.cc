#include "kernel/lang/i18nutils.h"

namespace hype::lang {

    hcpp::size_t i18n_len(const char* s) noexcept {
        hcpp::size_t n = 0;
        if (s == nullptr) return 0;
        while (s[n] != 0) ++n;
        return n;
    }

    bool i18n_eq(const char* a, const char* b) noexcept {
        if (a == nullptr || b == nullptr) return false;
        hcpp::size_t i = 0;
        while (a[i] != 0 && b[i] != 0) {
            if (a[i] != b[i]) return false;
            ++i;
        }
        return a[i] == b[i];
    }

    hcpp::u32 i18n_hash(const char* s) noexcept {
        hcpp::u32 h = 2166136261u;
        if (s == nullptr) return h;
        while (*s != 0) {
            h ^= static_cast<hcpp::u8>(*s++);
            h *= 16777619u;
        }
        return h;
    }

    hcpp::size_t i18n_utf8_truncate(const char* s, hcpp::size_t cap) noexcept {
        if (s == nullptr) return 0;
        hcpp::size_t n = 0;
        hcpp::size_t last_boundary = 0;
        while (n < cap && s[n] != 0) {
            // continuation bytes carry 10xxxxxx — a boundary is any byte
            // that is not a continuation
            if ((static_cast<hcpp::u8>(s[n]) & 0xC0) != 0x80) {
                last_boundary = n;
            }
            ++n;
        }
        if (n <= cap) return n;
        return last_boundary;
    }
}
