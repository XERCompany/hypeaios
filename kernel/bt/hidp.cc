#include "hidp.h"
#include "kernel/serial.hpp"

// bluetooth hid host (hidp profile) — spec facts from the published
// hidp specification: two l2cap channels (control psm 0x11, interrupt
// psm 0x13), reports arrive on interrupt as input/output/feature
// reports; boot protocol for keyboards/mice gives fixed report
// layouts (keyboard: 1 modifier byte + reserved + 6 keycodes;
// mouse: buttons + x/y/wheel). host role: we accept reports from
// paired devices and route them into the input pipeline.

namespace hype::bt {
    namespace {
        // hidp header: upper nibble message type, lower nibble params
        // types: handshake 0x0, control 0x1, get_report 0x4, data 0xA
    }
    bool hidp_parse_report(const hcpp::u8* data, hcpp::size_t len,
                           HidpReport& out) noexcept {
        if (len < 1 || data == nullptr) return false;
        const hcpp::u8 hdr = data[0];
        const hcpp::u8 type = hdr >> 4;
        if (type != 0xA) return false;  // DATA messages only in v1
        out.report_type = hdr & 0x0F;   // 0 other,1 input,2 output,3 feature
        out.data = data + 1;
        out.len = len - 1;
        out.valid = out.report_type == 1;
        return true;
    }
    bool hidp_boot_keyboard(const hcpp::u8* report, hcpp::size_t len,
                            HidpKeyboard& out) noexcept {
        if (len < 8 || report == nullptr) return false;
        // boot protocol fixed layout — spec facts
        out.modifiers = report[0];
        for (int i = 0; i < 6; ++i) out.keys[i] = report[2 + i];
        out.valid = true;
        return true;
    }
    bool hidp_boot_mouse(const hcpp::u8* report, hcpp::size_t len,
                         HidpMouse& out) noexcept {
        if (len < 3 || report == nullptr) return false;
        out.buttons = report[0];
        // x/y are signed displacements — spec facts
        out.dx = static_cast<hcpp::i8>(report[1]);
        out.dy = static_cast<hcpp::i8>(report[2]);
        out.wheel = len > 3 ? static_cast<hcpp::i8>(report[3]) : 0;
        out.valid = true;
        return true;
    }
    bool hidp_selftest() noexcept {
        // input report carrying boot keyboard frame
        const hcpp::u8 frame[9] = {0xA1, 0x02, 0x00, 0x04, 0x05, 0, 0, 0, 0};
        HidpReport r;
        bool ok = hidp_parse_report(frame, sizeof frame, r) && r.valid &&
                  r.report_type == 1 && r.len == 8;
        HidpKeyboard k;
        ok = ok && hidp_boot_keyboard(r.data, r.len, k) &&
             k.modifiers == 0x02 && k.keys[0] == 0x04;
        const hcpp::u8 mframe[4] = {0xA1, 0x01, 0xFE, 0x02};
        HidpReport mr;
        HidpMouse m;
        ok = ok && hidp_parse_report(mframe, sizeof mframe, mr) &&
             hidp_boot_mouse(mr.data, mr.len, m) &&
             m.buttons == 1 && m.dx == -2 && m.dy == 2;
        serial::write(ok ? "hidp selftest=ok\r\n" : "hidp selftest=fail\r\n");
        return ok;
    }
}
