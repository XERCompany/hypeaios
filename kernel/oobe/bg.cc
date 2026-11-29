#include "bg.h"

extern "C" void oobe_asm_hspan_blend(hcpp::u32* dst, hcpp::u64 count,
                                     hcpp::u32 color, hcpp::u32 alpha);

namespace hype::oobe::bg {
namespace {

    // deterministic LCG — same board every boot, no state to manage
    hcpp::u32 lcg(hcpp::u32& s) noexcept {
        s = s * 1664525u + 1013904223u;
        return s >> 8;
    }

    constexpr hcpp::u32 CORE = 0xFF2A20;   // hot red trace core
    constexpr hcpp::u32 BLOOM = 0xC01812;  // softer red bloom
    constexpr hcpp::u32 DOT = 0xFF4030;    // vias / pulse dots

    inline void hspan(hcpp::graphics::Framebuffer& fb, hcpp::i32 x, hcpp::i32 y,
                      hcpp::i32 len, hcpp::u32 color, hcpp::u32 alpha) noexcept {
        if (y < 0 || y >= static_cast<hcpp::i32>(fb.height()) || len <= 0) return;
        if (x < 0) { len += x; x = 0; }
        const hcpp::i32 w = static_cast<hcpp::i32>(fb.width());
        if (x + len > w) len = w - x;
        if (len <= 0) return;
        volatile hcpp::u8* base = fb.base() + static_cast<hcpp::u64>(y) * fb.pitch() +
                                  static_cast<hcpp::u64>(x) * 4;
        oobe_asm_hspan_blend(reinterpret_cast<hcpp::u32*>(const_cast<hcpp::u8*>(base)),
                             static_cast<hcpp::u64>(len), color, alpha);
    }

    // glowing horizontal trace: bright core + bloom passes above/below
    void trace_h(hcpp::graphics::Framebuffer& fb, hcpp::i32 x, hcpp::i32 y,
                 hcpp::i32 len) noexcept {
        hspan(fb, x, y, len, CORE, 210);
        hspan(fb, x, y - 1, len, BLOOM, 70);
        hspan(fb, x, y + 1, len, BLOOM, 70);
        hspan(fb, x, y - 2, len, BLOOM, 28);
        hspan(fb, x, y + 2, len, BLOOM, 28);
    }

    void dot(ui::Canvas& canvas, hcpp::i32 x, hcpp::i32 y, hcpp::u32 rgb,
             hcpp::u8 alpha) noexcept {
        canvas.fill_rect_alpha(ui::Rect{x - 1, y - 1, 3, 3}, canvas.color(rgb), alpha);
        canvas.fill_rect_alpha(ui::Rect{x - 2, y, 5, 1}, canvas.color(rgb),
                               static_cast<hcpp::u8>(alpha / 3));
    }

}  // namespace

    void paint_circuit(ui::Canvas& canvas, const ui::Rect& screen,
                       hcpp::u32 anim_tick) noexcept {
        hcpp::graphics::Framebuffer& fb = canvas.target();
        // deep black-red substrate
        canvas.fill_rect(screen, canvas.color(0x070202));
        const hcpp::u32 dark = canvas.color(0x000000);

        // ---- chip blocks: dark rectangles with faint glowing outlines ----
        hcpp::u32 seed = 0xC1CCu;
        for (hcpp::u32 c = 0; c < 16; ++c) {
            const hcpp::i32 cw = 90 + static_cast<hcpp::i32>(lcg(seed) % 220);
            const hcpp::i32 ch = 46 + static_cast<hcpp::i32>(lcg(seed) % 130);
            const hcpp::i32 cx = static_cast<hcpp::i32>(lcg(seed) %
                                 static_cast<hcpp::u32>(screen.w > cw ? screen.w - cw : 1));
            const hcpp::i32 cy = static_cast<hcpp::i32>(lcg(seed) %
                                 static_cast<hcpp::u32>(screen.h > ch ? screen.h - ch : 1));
            canvas.fill_rect_alpha(ui::Rect{cx, cy, cw, ch}, dark, 165);
            const hcpp::u32 edge = canvas.color(0xE02018);
            canvas.fill_rect_alpha(ui::Rect{cx, cy, cw, 1}, edge, 95);
            canvas.fill_rect_alpha(ui::Rect{cx, cy + ch - 1, cw, 1}, edge, 95);
            canvas.fill_rect_alpha(ui::Rect{cx, cy, 1, ch}, edge, 95);
            canvas.fill_rect_alpha(ui::Rect{cx + cw - 1, cy, 1, ch}, edge, 95);
        }

        // ---- trace lanes: horizontal runs on a 26px grid with via dots ----
        const hcpp::i32 pitch = 26;
        hcpp::u32 lane = 0;
        for (hcpp::i32 y = 13; y < screen.h; y += pitch, ++lane) {
            hcpp::u32 lseed = 0x7ACE0000u + lane * 977u;
            hcpp::i32 x = -static_cast<hcpp::i32>(lcg(lseed) % 120);
            while (x < screen.w) {
                const hcpp::i32 len = 60 + static_cast<hcpp::i32>(lcg(lseed) % 260);
                if ((lcg(lseed) & 3u) != 0) {
                    trace_h(fb, x, y, len);
                    // via dots at segment ends
                    dot(canvas, x + 2, y, DOT, 200);
                    dot(canvas, x + len - 2, y, DOT, 200);
                }
                x += len + 24 + static_cast<hcpp::i32>(lcg(lseed) % 90);
            }
            // vertical jumpers — sparse, some lanes only
            if ((lane & 3u) == 1u) {
                const hcpp::i32 jx = static_cast<hcpp::i32>(
                    (lane * 613u) % static_cast<hcpp::u32>(screen.w > 40 ? screen.w - 40 : 1)) + 20;
                const hcpp::u32 v = canvas.color(CORE);
                for (hcpp::i32 yy = y - pitch; yy < y + pitch; ++yy) {
                    canvas.fill_rect_alpha(ui::Rect{jx, yy, 1, 1}, v, 110);
                }
            }
        }

        // ---- traveling pulses: bright dots riding the trace lanes ----
        for (hcpp::u32 p = 0; p < 6; ++p) {
            const hcpp::i32 lane_y = 13 + static_cast<hcpp::i32>((p * 4 + 1) % 8) * pitch * 2;
            if (lane_y >= screen.h) continue;
            const hcpp::i32 speed = 3 + static_cast<hcpp::i32>(p % 3);
            const hcpp::i32 span = screen.w + 120;
            hcpp::i32 px = (static_cast<hcpp::i32>(anim_tick) * speed +
                            static_cast<hcpp::i32>(p) * 311) % span - 60;
            // hot head + short fading tail
            dot(canvas, px, lane_y, 0xFF8060, 255);
            for (hcpp::i32 t = 1; t <= 6; ++t) {
                hspan(fb, px - t * 6, lane_y, 5, CORE,
                      static_cast<hcpp::u32>(150 - t * 22));
            }
        }

        // ---- scanlines + vignette — keep the cyberpunk finish ----
        for (hcpp::i32 sy = 0; sy < screen.h; sy += 4)
            canvas.fill_rect_alpha(ui::Rect{0, sy, screen.w, 1}, dark, 30);
        for (hcpp::i32 band = 0; band < 5; ++band) {
            const hcpp::u8 a = static_cast<hcpp::u8>(40 - band * 7);
            const hcpp::i32 t = band * 14;
            canvas.fill_rect_alpha(ui::Rect{0, t, screen.w, 12}, dark, a);
            canvas.fill_rect_alpha(ui::Rect{0, screen.h - t - 12, screen.w, 12}, dark, a);
            canvas.fill_rect_alpha(ui::Rect{t, 0, 12, screen.h}, dark, a);
            canvas.fill_rect_alpha(ui::Rect{screen.w - t - 12, 0, 12, screen.h}, dark, a);
        }
    }

}  // namespace hype::oobe::bg
