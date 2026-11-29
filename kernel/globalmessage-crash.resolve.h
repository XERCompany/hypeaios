#pragma once

#include "hcpp/types.hpp"

// Crash resolution: translates the raw vector + error code into a
// precise human description and the most likely subsystem at fault.

namespace hype::globalmessage_crash_resolve {

    // One or two short lines describing what the error code means for
    // this vector (page fault access type, gp selector source, ...).
    // Writes into out/cap, newline-separated, NUL-terminated.
    void describe(hcpp::u64 vector, hcpp::u64 error, char* out,
                  hcpp::u32 cap) noexcept;

}
