#pragma once

#include "hcpp/graphics/framebuffer.hpp"
#include "hcpp/types.hpp"

// Crash screen core: owns the visual identity of the death screen —
// the deep-blue gradient field, the header band, the panel frames.
// All drawing goes straight into the panic framebuffer; no heap.

namespace hype::cscreen {

    // Palette (RGB triplets; encode through the framebuffer).
    struct Palette {
        hcpp::u32 bg_top;
        hcpp::u32 bg_bottom;
        hcpp::u32 title;
        hcpp::u32 accent;
        hcpp::u32 dim;
        hcpp::u32 panel;
    };

    // Fills the screen with the vertical crash gradient.
    void paint_background(hcpp::graphics::Framebuffer& fb) noexcept;

    // Draws the thin separator band used under the header.
    void paint_separator(hcpp::graphics::Framebuffer& fb, hcpp::u32 y) noexcept;

    // Draws a framed panel rectangle (border only).
    void paint_frame(hcpp::graphics::Framebuffer& fb, hcpp::u32 x, hcpp::u32 y,
                     hcpp::u32 w, hcpp::u32 h, hcpp::u32 color) noexcept;

    // Resolves the palette in framebuffer-encoded colors.
    Palette palette(const hcpp::graphics::Framebuffer& fb) noexcept;

}
