#pragma once

#include "hcpp/graphics/framebuffer.hpp"
#include "hcpp/types.hpp"

// Screen-report text printer: line-oriented writer that renders the
// crash report onto the panic framebuffer with a fixed pitch, tracking
// the cursor so modules emit lines without layout math.

namespace hype::textprinter {

    struct ScreenPrinter {
        hcpp::graphics::Framebuffer* fb = nullptr;
        hcpp::u32 x = 0;
        hcpp::u32 y = 0;
        hcpp::u32 line_pitch = 10;  // bitmap glyph 7px + leading at scale 1
        hcpp::u32 scale = 1;
        hcpp::u32 color = 0;
    };

    void begin(ScreenPrinter& printer, hcpp::graphics::Framebuffer& fb,
               hcpp::u32 x, hcpp::u32 y, hcpp::u32 color,
               hcpp::u32 scale = 1) noexcept;

    // Prints one line and advances the cursor; embedded '\n' characters
    // start additional lines at the original x.
    void line(ScreenPrinter& printer, const char* text) noexcept;

    // Advances without printing.
    void skip(ScreenPrinter& printer, hcpp::u32 lines = 1) noexcept;

}
