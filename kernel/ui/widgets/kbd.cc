#include "kernel/ui/widgets/kbd.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    Kbd::Kbd(hcpp::StringView keys) noexcept { set_keys(keys); }

    void Kbd::set_keys(hcpp::StringView keys) noexcept {
        hcpp::u32 n = keys.size() < sizeof(keys_) - 1
                          ? static_cast<hcpp::u32>(keys.size())
                          : static_cast<hcpp::u32>(sizeof(keys_) - 1);
        for (hcpp::u32 i = 0; i < n; ++i) keys_[i] = keys[i];
        keys_[n] = '\0';
    }

    hcpp::StringView Kbd::keys() const noexcept {
        hcpp::u32 n = 0;
        while (keys_[n] != '\0') ++n;
        return hcpp::StringView{keys_, n};
    }

    Size Kbd::measure(Size) noexcept {
        hcpp::i32 w = 22;
        if (hype::font::hypefont_ready()) {
            w = text_sdf_measure(keys(), 11) + 12;
        }
        return Size{w, 20};
    }

    void Kbd::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rounded_rect(r, 4, canvas.color(theme.muted));
        // inset keycap feel: bright top hairline, dark bottom edge
        canvas.stroke_rounded_rect(r, 4, canvas.color(theme.border_strong));
        canvas.fill_rect_alpha(Rect{r.x + 1, r.y + r.h - 2, r.w - 2, 1},
                               canvas.color(0x000000), 90);
        if (!hype::font::hypefont_ready()) return;
        const hcpp::StringView t = keys();
        const hcpp::u32 px = 11;
        const hcpp::i32 tw = text_sdf_measure(t, px);
        const hcpp::i32 lh = static_cast<hcpp::i32>(
            hype::font::text_line_height(px));
        draw_text_sdf_styled(canvas, r.x + (r.w - tw) / 2,
                             r.y + (r.h - lh) / 2 - 1, t,
                             canvas.color(theme.muted_fg), px, 96, false);
    }

}  // namespace hype::ui
