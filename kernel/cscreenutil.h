#pragma once

#include "hcpp/types.hpp"

// Small formatting helpers shared by the crash-screen modules.
// Everything writes into caller-owned buffers; no allocation.

namespace hype::cscreenutil {

    // Writes value as zero-padded lowercase hex into out (cap bytes incl.
    // NUL). digits selects nibble count (16 = full u64). Returns out.
    char* hex64(hcpp::u64 value, char* out, hcpp::size_t cap,
                hcpp::u8 digits = 16) noexcept;

    // Writes a decimal u32. Returns out.
    char* dec32(hcpp::u32 value, char* out, hcpp::size_t cap) noexcept;

    // Copies src into out, NUL-terminated, clipped to cap. Returns out.
    char* copy(char* out, hcpp::size_t cap, const char* src) noexcept;

    // Length of a NUL-terminated string.
    hcpp::size_t len(const char* s) noexcept;

}
