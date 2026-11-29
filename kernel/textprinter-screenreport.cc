#include "kernel/textprinter-screenreport.h"

#include "hcpp/graphics/text.hpp"

namespace hype::textprinter {

    void begin(ScreenPrinter& printer, hcpp::graphics::Framebuffer& fb,
               hcpp::u32 x, hcpp::u32 y, hcpp::u32 color,
               hcpp::u32 scale) noexcept {
        printer.fb = &fb;
        printer.x = x;
        printer.y = y;
        printer.color = color;
        printer.scale = scale;
        printer.line_pitch = 10 * scale;
    }

    void line(ScreenPrinter& printer, const char* text) noexcept {
        if (printer.fb == nullptr || !printer.fb->valid()) {
            return;
        }
        const char* segment = text;
        hcpp::u32 dx = printer.x;
        for (const char* p = text; ; ++p) {
            if (*p == '\n' || *p == '\0') {
                const hcpp::u32 len = static_cast<hcpp::u32>(p - segment);
                if (len != 0) {
                    hcpp::graphics::draw_text(
                        *printer.fb, dx, printer.y,
                        hcpp::StringView(segment, len), printer.color,
                        printer.scale);
                }
                printer.y += printer.line_pitch;
                if (*p == '\0') break;
                segment = p + 1;
            }
        }
    }

    void skip(ScreenPrinter& printer, hcpp::u32 lines) noexcept {
        printer.y += printer.line_pitch * lines;
    }

}
