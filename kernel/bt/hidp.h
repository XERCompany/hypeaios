#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // hidp host role — see hidp.cc for scope notes
    struct HidpReport {
        hcpp::u8 report_type = 0;
        const hcpp::u8* data = nullptr;
        hcpp::size_t len = 0;
        bool valid = false;
    };
    struct HidpKeyboard {
        hcpp::u8 modifiers = 0;
        hcpp::u8 keys[6] = {};
        bool valid = false;
    };
    struct HidpMouse {
        hcpp::u8 buttons = 0;
        hcpp::i8 dx = 0, dy = 0, wheel = 0;
        bool valid = false;
    };
    bool hidp_parse_report(const hcpp::u8* data, hcpp::size_t len,
                           HidpReport& out) noexcept;
    bool hidp_boot_keyboard(const hcpp::u8* report, hcpp::size_t len,
                            HidpKeyboard& out) noexcept;
    bool hidp_boot_mouse(const hcpp::u8* report, hcpp::size_t len,
                         HidpMouse& out) noexcept;
    bool hidp_selftest() noexcept;
}
