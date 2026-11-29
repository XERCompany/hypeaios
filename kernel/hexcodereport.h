#pragma once

#include "hcpp/types.hpp"

// Hex dump report: formats memory windows around the death rip/rsp as
// classic hex+ascii lines into a caller buffer.

namespace hype::hexcodereport {

    // Formats up to `bytes` (clipped to 64) starting at `address` as
    // 16-bytes-per-row text lines into out/cap. Memory is read through a
    // guarded copy: rows that would fault are reported as "??" bytes.
    // Returns the number of bytes written into out.
    hcpp::u32 format_window(char* out, hcpp::u32 cap, hcpp::u64 address,
                            hcpp::u32 bytes) noexcept;

}
