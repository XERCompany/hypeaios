#include "kernel/out-dump-report.h"

#include "kernel/cdeadstate.h"
#include "kernel/cscreenutil.h"
#include "kernel/globalmessage-crash.resolve.h"
#include "kernel/keystatedead.h"
#include "kernel/serial.hpp"

namespace hype::outdump {

    namespace {

        void field(const char* name, hcpp::u64 value) noexcept {
            char buf[17];
            serial::write(name);
            serial::write_char('=');
            serial::write(cscreenutil::hex64(value, buf, sizeof(buf)));
        }

        void field_pair(const char* a, hcpp::u64 va, const char* b,
                        hcpp::u64 vb) noexcept {
            field(a, va);
            serial::write("  ");
            field(b, vb);
            serial::write("\r\n");
        }

    }

    void report_exception() noexcept {
        const cdeadstate::DeadState& st = cdeadstate::state();
        if (!st.valid) {
            report_plain();
            return;
        }
        serial::write("rip/rsp:\r\n");
        field_pair("  rip", st.rip, "rsp", st.rsp);
        field_pair("  cs", st.cs, "ss", st.ss);
        field("  rflags", st.rflags);
        serial::write("\r\nerror:\r\n  ");
        field("code", st.error);
        serial::write("\r\n  ");
        char desc[96];
        globalmessage_crash_resolve::describe(st.vector, st.error, desc,
                                              sizeof(desc));
        serial::write(desc);
        serial::write("\r\n");
        if (st.has_cr2) {
            field("  cr2", st.cr2);
            serial::write("\r\n");
        }
        serial::write("registers:\r\n");
        field_pair("  rax", st.rax, "rbx", st.rbx);
        field_pair("  rcx", st.rcx, "rdx", st.rdx);
        field_pair("  rsi", st.rsi, "rdi", st.rdi);
        field_pair("  rbp", st.rbp, "r8", st.r8);
        field_pair("  r9", st.r9, "r10", st.r10);
        field_pair("  r11", st.r11, "r12", st.r12);
        field_pair("  r13", st.r13, "r14", st.r14);
        field("  r15", st.r15);
        serial::write("\r\n");
        hcpp::u8 keys[keystatedead::key_trail_cap];
        const hcpp::u32 nk = keystatedead::trail(keys, sizeof(keys));
        if (nk != 0) {
            serial::write("key trail:");
            for (hcpp::u32 i = 0; i < nk; ++i) {
                char buf[17];
                serial::write_char(' ');
                serial::write(
                    cscreenutil::hex64(keys[i], buf, sizeof(buf), 2));
            }
            serial::write("\r\n");
        }
    }

    void report_plain() noexcept {
        serial::write("no exception frame captured\r\n");
    }

}
