#pragma once

#include "hcpp/types.hpp"
#include "hcpp/graphics/framebuffer.hpp"

namespace hype::oobe {

    // First-run out-of-box experience: 7-step wizard shown once before the
    // greeter when settings "oobe.done" is unset. Each step persists its
    // answers into the settings/sql store as it completes.
    //
    // Steps: 1 language, 2 timezone, 3 audio output, 4 network,
    // 5 user creation + credential method, 6 VPN, 7 geo/domain/hostname.
    enum class Step : hcpp::u8 {
        Language = 0, Timezone, Audio, Network, User, Vpn, Identity, Done
    };

    bool oobe_needed() noexcept;
    void oobe_begin(hcpp::graphics::Framebuffer& fb) noexcept;
    bool oobe_active() noexcept;
    // Pumps one frame: repaints when dirty or on animation tick.
    void oobe_frame(hcpp::graphics::Framebuffer& fb) noexcept;
    bool oobe_handle_char(char ascii) noexcept;
    bool oobe_handle_key(hcpp::u16 code) noexcept;
    bool oobe_handle_click(hcpp::i32 x, hcpp::i32 y) noexcept;

}  // namespace hype::oobe
