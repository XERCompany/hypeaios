#include "kernel/globalmessage-crash.resolve.h"

#include "kernel/cscreenutil.h"

namespace hype::globalmessage_crash_resolve {

    void describe(hcpp::u64 vector, hcpp::u64 error, char* out,
                  hcpp::u32 cap) noexcept {
        if (cap == 0) return;
        out[0] = '\0';
        if (vector == 14) {
            const char* access = (error & 2) ? "write" : "read";
            const char* ring = (error & 4) ? "user" : "supervisor";
            const char* presence = (error & 1) ? "protection" : "not-present";
            char line[96];
            line[0] = '\0';
            cscreenutil::copy(line, sizeof(line), "page fault: ");
            hcpp::size_t n = cscreenutil::len(line);
            cscreenutil::copy(line + n, sizeof(line) - n, access);
            n = cscreenutil::len(line);
            cscreenutil::copy(line + n, sizeof(line) - n, " in ");
            n = cscreenutil::len(line);
            cscreenutil::copy(line + n, sizeof(line) - n, ring);
            n = cscreenutil::len(line);
            cscreenutil::copy(line + n, sizeof(line) - n, " mode, page ");
            n = cscreenutil::len(line);
            cscreenutil::copy(line + n, sizeof(line) - n, presence);
            cscreenutil::copy(out, cap, line);
            return;
        }
        if (vector == 13) {
            cscreenutil::copy(out, cap,
                              (error & 1)
                                  ? "general protection: external event"
                                  : "general protection: selector or privilege violation");
            return;
        }
        if (vector == 0) {
            cscreenutil::copy(out, cap,
                              "divide error: divisor was zero or quotient overflow");
            return;
        }
        if (vector == 6) {
            cscreenutil::copy(out, cap,
                              "invalid opcode: cpu hit an instruction it cannot execute");
            return;
        }
        if (vector == 8) {
            cscreenutil::copy(out, cap,
                              "double fault: the fault handler itself faulted");
            return;
        }
        cscreenutil::copy(out, cap, "see vector number in the register report");
    }

}
