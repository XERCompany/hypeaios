#pragma once

// String helpers for the i18n subsystem: length, equality and hash
// over utf-8 byte sequences. No allocation, no libc.

#include "hcpp/types.hpp"

namespace hype::lang {

    hcpp::size_t i18n_len(const char* s) noexcept;
    bool i18n_eq(const char* a, const char* b) noexcept;
    // FNV-1a over bytes — used by the parser for key lookup.
    hcpp::u32 i18n_hash(const char* s) noexcept;
    // utf-8 safe truncation: returns byte count not exceeding cap that
    // ends on a codepoint boundary.
    hcpp::size_t i18n_utf8_truncate(const char* s, hcpp::size_t cap) noexcept;
}
