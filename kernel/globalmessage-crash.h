#pragma once

#include "hcpp/types.hpp"

// Global crash message: composes the banner lines of the death screen —
// the big header, the stop reason and the short human advice.

namespace hype::globalmessage_crash {

    struct CrashBanner {
        const char* title;     // "KERNEL PANIC"
        const char* subtitle;  // reason or exception name
        const char* advice;    // one-line human guidance
    };

    CrashBanner compose(const char* reason_or_null,
                        const char* exception_or_null) noexcept;

}
