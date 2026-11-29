#pragma once

#include "hcpp/types.hpp"

// Key state at death: the last scancodes the input layer saw before the
// crash, so the report can say what the user was doing. Fed by the
// input path during normal operation; read only from the crash screen.

namespace hype::keystatedead {

    constexpr hcpp::u32 key_trail_cap = 8;

    // Records one scancode; called from the keyboard handler path.
    // Cheap: one indexed store, no locking (single producer).
    void note_key(hcpp::u8 scancode) noexcept;

    // Copies the trailing scancodes (oldest first) into out, returns the
    // count, zero when input never initialized.
    hcpp::u32 trail(hcpp::u8* out, hcpp::u32 cap) noexcept;

}
