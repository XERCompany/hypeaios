#include "kernel/panic.h"

#include "hcpp/graphics/text.hpp"
#include "kernel/arch/x86/cpu.h"
#include "kernel/cdeadstate.h"
#include "kernel/font/hypefont.h"
#include "kernel/font/hypetext.h"
#include "kernel/cscreen.h"
#include "kernel/cscreenutil.h"
#include "kernel/globalmessage-crash.h"
#include "kernel/globalmessage-crash.resolve.h"
#include "kernel/hexcodereport.h"
#include "kernel/keystatedead.h"
#include "kernel/log/crashdump.h"
#include "kernel/out-dump-report.h"
#include "kernel/serial.hpp"
#include "kernel/textprinter-screenreport.h"

namespace hype {
    namespace {

        constexpr hcpp::u64 vector_page_fault = 14;
        constexpr hcpp::u64 pf_error_present = 1U << 0;
        constexpr hcpp::u64 pf_error_write = 1U << 1;
        constexpr hcpp::u64 pf_error_user = 1U << 2;
        constexpr hcpp::u64 pf_error_reserved = 1U << 3;
        constexpr hcpp::u64 pf_error_fetch = 1U << 4;

        const char* const exception_names[32] = {
            "#DE divide error",              // 0
            "#DB debug",                     // 1
            "NMI non-maskable interrupt",    // 2
            "#BP breakpoint",                // 3
            "#OF overflow",                  // 4
            "#BR bound range exceeded",      // 5
            "#UD invalid opcode",            // 6
            "#NM device not available",      // 7
            "#DF double fault",              // 8
            "coprocessor segment overrun",   // 9
            "#TS invalid tss",               // 10
            "#NP segment not present",       // 11
            "#SS stack segment fault",       // 12
            "#GP general protection fault",  // 13
            "#PF page fault",                // 14
            "reserved",                      // 15
            "#MF x87 floating-point error",  // 16
            "#AC alignment check",           // 17
            "#MC machine check",             // 18
            "#XM simd floating-point",       // 19
            "#VE virtualization",            // 20
            "#CP control protection",        // 21
            "reserved",                      // 22
            "reserved",                      // 23
            "reserved",                      // 24
            "reserved",                      // 25
            "reserved",                      // 26
            "reserved",                      // 27
            "reserved",                      // 28
            "#VC vmm communication",         // 29
            "#SX security",                  // 30
            "reserved",                      // 31
        };

        hcpp::graphics::Framebuffer panic_fb;
        volatile bool panic_active = false;

        void write_field(hcpp::StringView name, hcpp::u64 value) noexcept {
            serial::write(name);
            serial::write_char('=');
            serial::write_hex64(value);
        }

        [[noreturn]] void halt_loop() noexcept {
            hype_cpu_disable_interrupts();
            for (;;) {
                hype_cpu_halt();
            }
        }

        // Beautiful death screen: gradient field, banner, resolution
        // line, register panel and a hex window around the death rip.
        // Composed entirely from the kernel/cscreen module suite.
        // Death screen: black field, everything centered with generous
        // padding, rendered in the proportional TTF face when the font
        // system is live (bitmap fallback otherwise).
        void panic_screen(hcpp::StringView line_a, hcpp::StringView line_b,
                          bool has_frame) noexcept {
            if (!panic_fb.valid()) {
                return;
            }
            cscreen::paint_background(panic_fb);
            const cscreen::Palette pal = cscreen::palette(panic_fb);
            const hcpp::u32 sw = panic_fb.width();
            const hcpp::u32 sh = panic_fb.height();
            const bool ttf = hype::font::hypefont_ready();

            const auto center_text = [&](hcpp::i32 y, const char* text,
                                         hcpp::u32 color, hcpp::u32 px) -> hcpp::i32 {
                hcpp::i32 w = 0;
                if (ttf) {
                    w = hype::font::text_measure(text, px);
                    hype::font::text_draw(panic_fb,
                        static_cast<hcpp::i32>(sw) / 2 - w / 2, y, text, color, px);
                    return y + hype::font::text_line_height(px);
                }
                hcpp::u32 len = 0;
                while (text[len] != '\0') ++len;
                const hcpp::u32 scale = px > 20 ? 3 : (px > 12 ? 2 : 1);
                w = static_cast<hcpp::i32>(len * 8 * scale);
                hcpp::graphics::draw_text(panic_fb,
                    static_cast<hcpp::i32>(sw) / 2 - w / 2, y, text, color, scale);
                return y + static_cast<hcpp::i32>(8 * scale + 6);
            };

            hcpp::i32 y = static_cast<hcpp::i32>(sh / 6);
            y = center_text(y, "HYPEAI OS", pal.title, 34) + 6;

            // Centered separator.
            const hcpp::u32 sep_w = sw / 2;
            panic_fb.fill_rect((sw - sep_w) / 2, static_cast<hcpp::u32>(y),
                               sep_w, 1, pal.panel);
            y += 22;

            const globalmessage_crash::CrashBanner banner =
                globalmessage_crash::compose(
                    line_a.empty() ? nullptr : line_a.data(),
                    line_b.empty() ? nullptr : line_b.data());
            y = center_text(y, banner.title, pal.accent, 24) + 4;
            y = center_text(y, banner.subtitle, pal.title, 15) + 2;
            y = center_text(y, banner.advice, pal.dim, 13) + 18;

            if (has_frame) {
                const cdeadstate::DeadState& st = cdeadstate::state();
                char desc[96];
                globalmessage_crash_resolve::describe(st.vector, st.error,
                                                      desc, sizeof(desc));
                y = center_text(y, desc, pal.accent, 14) + 10;

                // Centered register panel with padding, 4 x 4 cells.
                hcpp::u32 panel_w = sw - 160;
                if (panel_w > 860) panel_w = 860;
                if (panel_w < 480) panel_w = sw > 560 ? sw - 80 : sw - 40;
                const hcpp::u32 px0 = (sw - panel_w) / 2;
                const hcpp::u32 panel_h = ttf ? 128 : 96;
                cscreen::paint_frame(panic_fb, px0, static_cast<hcpp::u32>(y),
                                     panel_w, panel_h, pal.panel);

                static const char* const names[] = {
                    "rip", "rsp", "rax", "rbx", "rcx", "rdx", "rsi", "rdi",
                    "rbp", "r8", "r9", "r10", "r12", "r13", "r14", "r15"};
                const hcpp::u64 values[] = {
                    st.rip, st.rsp, st.rax, st.rbx, st.rcx, st.rdx, st.rsi,
                    st.rdi, st.rbp, st.r8, st.r9, st.r10, st.r12, st.r13,
                    st.r14, st.r15};
                const hcpp::u32 col_w = panel_w / 4;
                const hcpp::u32 row_h = (panel_h - 16) / 4;
                hcpp::u32 mono = hype::font::font_max_faces;
                if (ttf) {
                    mono = hype::font::hypefont_face_named("DejaVuSansMono");
                }
                for (hcpp::u32 i = 0; i < 16; ++i) {
                    const hcpp::u32 cx = px0 + 14 + (i % 4) * col_w;
                    const hcpp::u32 cy = static_cast<hcpp::u32>(y) + 8 + (i / 4) * row_h;
                    char buf[17];
                    cscreenutil::hex64(values[i], buf, sizeof(buf));
                    if (ttf) {
                        if (mono < hype::font::font_max_faces) {
                            hype::font::hypefont_select(mono);
                        }
                        hype::font::text_draw(panic_fb, cx, cy, names[i], pal.dim, 11);
                        hype::font::text_draw(panic_fb, cx + 34, cy, buf, pal.title, 11);
                    } else {
                        hcpp::graphics::draw_text(panic_fb, cx, cy, names[i], pal.dim, 1);
                        hcpp::graphics::draw_text(panic_fb, cx + 30, cy, buf, pal.title, 1);
                    }
                }
                y += static_cast<hcpp::i32>(panel_h) + 22;

                y = center_text(y, "memory at rip", pal.dim, 12) + 8;
                static char hexbuf[1500];
                hexbuf[0] = '\0';
                hexcodereport::format_window(hexbuf, sizeof(hexbuf) - 1,
                                             st.rip, 64);
                // Hex rows are monospace-dependent: bitmap printer centered
                // per line, or the mono TTF face when live.
                if (mono < hype::font::font_max_faces) {
                    hype::font::hypefont_select(mono);
                }
                hcpp::u32 rowstart = 0;
                for (hcpp::u32 i = 0; i <= sizeof(hexbuf) - 1; ++i) {
                    if (hexbuf[i] == '\n' || hexbuf[i] == '\0') {
                        char rowbuf[96];
                        hcpp::u32 rl = i - rowstart;
                        if (rl >= sizeof(rowbuf)) rl = sizeof(rowbuf) - 1;
                        for (hcpp::u32 c = 0; c < rl; ++c) rowbuf[c] = hexbuf[rowstart + c];
                        rowbuf[rl] = '\0';
                        y = center_text(y, rowbuf, pal.title, ttf ? 11 : 12);
                        rowstart = i + 1;
                        if (hexbuf[i] == '\0') break;
                    }
                }
                y += 14;

                hcpp::u8 keys[keystatedead::key_trail_cap];
                const hcpp::u32 nk = keystatedead::trail(keys, sizeof(keys));
                if (nk != 0) {
                    char keyline[64];
                    keyline[0] = '\0';
                    cscreenutil::copy(keyline, sizeof(keyline), "keys: ");
                    hcpp::size_t kn = cscreenutil::len(keyline);
                    for (hcpp::u32 i = 0; i < nk; ++i) {
                        char kb[8];
                        cscreenutil::hex64(keys[i], kb, sizeof(kb), 2);
                        cscreenutil::copy(keyline + kn, sizeof(keyline) - kn, kb);
                        kn = cscreenutil::len(keyline);
                        if (kn + 1 < sizeof(keyline)) {
                            keyline[kn++] = ' ';
                            keyline[kn] = '\0';
                        }
                    }
                    y = center_text(y, keyline, pal.dim, 12);
                }
            } else {
                y = center_text(y,
                    "no exception frame - panic was raised directly", pal.dim, 13);
            }

            center_text(static_cast<hcpp::i32>(sh) - 48,
                        "SYSTEM HALTED - SEE SERIAL LOG", pal.accent, 13);
        }

        void dump_registers(const InterruptRegisters& regs) noexcept {
            write_field("rip", regs.rip);
            serial::write("  ");
            write_field("cs", regs.cs);
            serial::write("  ");
            write_field("rflags", regs.rflags);
            serial::write("\r\n");
            write_field("rsp", regs.rsp);
            serial::write("  ");
            write_field("ss", regs.ss);
            serial::write("\r\n");
            if (regs.vector == vector_page_fault) {
                write_field("cr2", hype_cpu_read_cr2());
                serial::write("  pf:");
                serial::write((regs.error & pf_error_present) != 0 ? "present" : "not-present");
                serial::write((regs.error & pf_error_write) != 0 ? " write" : " read");
                serial::write((regs.error & pf_error_user) != 0 ? " user" : " supervisor");
                if ((regs.error & pf_error_reserved) != 0) serial::write(" reserved-bit");
                if ((regs.error & pf_error_fetch) != 0) serial::write(" fetch");
                serial::write("\r\n");
            }
            write_field("rax", regs.rax);
            serial::write("  ");
            write_field("rbx", regs.rbx);
            serial::write("  ");
            write_field("rcx", regs.rcx);
            serial::write("  ");
            write_field("rdx", regs.rdx);
            serial::write("\r\n");
            write_field("rsi", regs.rsi);
            serial::write("  ");
            write_field("rdi", regs.rdi);
            serial::write("  ");
            write_field("rbp", regs.rbp);
            serial::write("\r\n");
            write_field("r8", regs.r8);
            serial::write("  ");
            write_field("r9", regs.r9);
            serial::write("  ");
            write_field("r10", regs.r10);
            serial::write("  ");
            write_field("r11", regs.r11);
            serial::write("\r\n");
            write_field("r12", regs.r12);
            serial::write("  ");
            write_field("r13", regs.r13);
            serial::write("  ");
            write_field("r14", regs.r14);
            serial::write("  ");
            write_field("r15", regs.r15);
            serial::write("\r\n");
        }

    }  // namespace

    const char* exception_name(hcpp::u64 vector) noexcept {
        return vector < 32 ? exception_names[vector] : "unknown";
    }

    void panic_bind_framebuffer(const hcpp::graphics::Framebuffer& framebuffer) noexcept {
        panic_fb = framebuffer;
    }

    [[noreturn]] void panic(hcpp::StringView reason) noexcept {
        hype_cpu_disable_interrupts();
        if (panic_active) {
            halt_loop();
        }
        panic_active = true;
        serial::write("\r\n*** KERNEL PANIC ***\r\nreason=");
        serial::write(reason);
        serial::write("\r\nsystem halted\r\n");
        cdeadstate::capture_plain();
        outdump::report_plain();
        // Persist the klog ring (U:/crash.log or the scratch LBA) before
        // the halt loop — issue #119. Bounded; cannot hang the path.
        crashdump_write("KERNEL PANIC", nullptr);
        panic_screen("KERNEL PANIC", reason, false);
        halt_loop();
    }

    [[noreturn]] void panic_exception(const InterruptRegisters& regs) noexcept {
        hype_cpu_disable_interrupts();
        if (panic_active) {
            halt_loop();
        }
        panic_active = true;
        serial::write("\r\n*** KERNEL PANIC ***\r\nexception vector=");
        serial::write_dec32(static_cast<hcpp::u32>(regs.vector));
        serial::write(" name=");
        serial::write(exception_name(regs.vector));
        serial::write("\r\n");
        write_field("error", regs.error);
        serial::write("\r\n");
        cdeadstate::capture(regs);
        outdump::report_exception();
        serial::write("system halted\r\n");
        // Persist the klog ring + panic frame (issue #119): the serial
        // lines above already sit in the ring via the serial tap; this
        // writes the file/LBA copy before halting.
        crashdump_write("KERNEL PANIC", &regs);
        panic_screen("KERNEL PANIC", exception_name(regs.vector), true);
        halt_loop();
    }

    bool panic_selftest() noexcept {
        // Verify every architecturally defined exception vector has a
        // proper name wired to the panic path. A live fault cannot be
        // triggered here because panic never returns.
        const hcpp::u64 defined[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
                                     12, 13, 14, 16, 17, 18, 19, 20, 21, 29, 30};
        for (hcpp::size_t i = 0; i < sizeof(defined) / sizeof(defined[0]); ++i) {
            const char* name = exception_name(defined[i]);
            if (name == nullptr || name[0] == 'r') {
                return false;  // "reserved" is not a real exception name
            }
        }
        return true;
    }

}  // namespace hype
