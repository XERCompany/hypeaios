#include "kernel/globalmessage-crash.h"

namespace hype::globalmessage_crash {

    CrashBanner compose(const char* reason_or_null,
                        const char* exception_or_null) noexcept {
        CrashBanner banner{};
        banner.title = "KERNEL PANIC";
        banner.subtitle =
            exception_or_null != nullptr
                ? exception_or_null
                : (reason_or_null != nullptr ? reason_or_null : "fatal error");
        banner.advice =
            "the system was halted to protect its state - see the report below";
        return banner;
    }

}
