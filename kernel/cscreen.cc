#include "kernel/cscreen.h"

namespace hype::cscreen {

    Palette palette(const hcpp::graphics::Framebuffer& fb) noexcept {
        Palette p{};
        p.bg_top = fb.encode_rgb(10, 26, 120);
        p.bg_bottom = fb.encode_rgb(4, 8, 56);
        p.title = fb.encode_rgb(240, 244, 255);
        p.accent = fb.encode_rgb(120, 190, 255);
        p.dim = fb.encode_rgb(140, 160, 220);
        p.panel = fb.encode_rgb(90, 140, 230);
        return p;
    }

    void paint_background(hcpp::graphics::Framebuffer& fb) noexcept {
        if (!fb.valid()) return;
        const hcpp::u32 h = fb.height();
        const hcpp::u32 w = fb.width();
        if (h == 0 || w == 0) return;
        // Vertical gradient in 32 bands: deep blue at the top fading
        // towards near-black blue at the bottom.
        for (hcpp::u32 band = 0; band < 32; ++band) {
            const hcpp::u32 y0 = h * band / 32;
            const hcpp::u32 y1 = h * (band + 1) / 32;
            const hcpp::u8 r = static_cast<hcpp::u8>(10 - (6 * band / 32));
            const hcpp::u8 g = static_cast<hcpp::u8>(26 - (18 * band / 32));
            const hcpp::u8 b = static_cast<hcpp::u8>(120 - (64 * band / 32));
            fb.fill_rect(0, y0, w, y1 - y0, fb.encode_rgb(r, g, b));
        }
    }

    void paint_separator(hcpp::graphics::Framebuffer& fb, hcpp::u32 y) noexcept {
        if (!fb.valid()) return;
        fb.fill_rect(32, y, fb.width() - 64, 2, fb.encode_rgb(90, 140, 230));
    }

    void paint_frame(hcpp::graphics::Framebuffer& fb, hcpp::u32 x, hcpp::u32 y,
                     hcpp::u32 w, hcpp::u32 h, hcpp::u32 color) noexcept {
        if (!fb.valid() || w < 4 || h < 4) return;
        fb.fill_rect(x, y, w, 1, color);
        fb.fill_rect(x, y + h - 1, w, 1, color);
        fb.fill_rect(x, y, 1, h, color);
        fb.fill_rect(x + w - 1, y, 1, h, color);
    }

}
