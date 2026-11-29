#include "kernel/cscreen.h"

namespace hype::cscreen {

    Palette palette(const hcpp::graphics::Framebuffer& fb) noexcept {
        Palette p{};
        p.bg_top = fb.encode_rgb(18, 18, 22);
        p.bg_bottom = fb.encode_rgb(0, 0, 0);
        p.title = fb.encode_rgb(240, 240, 245);
        p.accent = fb.encode_rgb(255, 82, 82);
        p.dim = fb.encode_rgb(150, 150, 160);
        p.panel = fb.encode_rgb(64, 64, 72);
        return p;
    }

    void paint_background(hcpp::graphics::Framebuffer& fb) noexcept {
        if (!fb.valid()) return;
        const hcpp::u32 h = fb.height();
        const hcpp::u32 w = fb.width();
        if (h == 0 || w == 0) return;
        // Vertical gradient in 32 bands: dark charcoal at the top fading
        // to pure black at the bottom.
        for (hcpp::u32 band = 0; band < 32; ++band) {
            const hcpp::u32 y0 = h * band / 32;
            const hcpp::u32 y1 = h * (band + 1) / 32;
            const hcpp::u8 v = static_cast<hcpp::u8>(18 - (18 * band / 32));
            fb.fill_rect(0, y0, w, y1 - y0, fb.encode_rgb(v, v, v + 4));
        }
    }

    void paint_separator(hcpp::graphics::Framebuffer& fb, hcpp::u32 y) noexcept {
        if (!fb.valid()) return;
        fb.fill_rect(32, y, fb.width() - 64, 1, fb.encode_rgb(64, 64, 72));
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
