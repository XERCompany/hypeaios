#include "kernel/ui/widgets/toggle.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    Toggle::Toggle(hcpp::StringView text) noexcept { set_text(text); }

    void Toggle::set_text(hcpp::StringView text) noexcept {
        hcpp::u32 n = text.size() < sizeof(text_) - 1
                          ? static_cast<hcpp::u32>(text.size())
                          : static_cast<hcpp::u32>(sizeof(text_) - 1);
        for (hcpp::u32 i = 0; i < n; ++i) text_[i] = text[i];
        text_[n] = '\0';
    }

    hcpp::StringView Toggle::text() const noexcept {
        hcpp::u32 n = 0;
        while (text_[n] != '\0') ++n;
        return hcpp::StringView{text_, n};
    }

    void Toggle::set_pressed(bool pressed) noexcept { pressed_ = pressed; }
    bool Toggle::pressed() const noexcept { return pressed_; }
    bool Toggle::toggle() noexcept { pressed_ = !pressed_; return pressed_; }

    Size Toggle::measure(Size) noexcept {
        hcpp::i32 w = 64;
        if (hype::font::hypefont_ready()) {
            w = text_sdf_measure(text(), 13) + 24;
        }
        return Size{w, 32};
    }

    void Toggle::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (pressed_) {
            canvas.fill_rounded_rect(r, 6, canvas.color(theme.accent_soft));
            canvas.stroke_rounded_rect(r, 6, canvas.color(theme.accent));
        } else {
            canvas.fill_rounded_rect(r, 6, canvas.color(theme.card));
            canvas.stroke_rounded_rect(r, 6, canvas.color(theme.border_strong));
        }
        if (!hype::font::hypefont_ready()) return;
        const hcpp::StringView t = text();
        const hcpp::u32 px = 13;
        const hcpp::i32 tw = text_sdf_measure(t, px);
        const hcpp::i32 lh = static_cast<hcpp::i32>(
            hype::font::text_line_height(px));
        draw_text_sdf_styled(canvas, r.x + (r.w - tw) / 2,
                             r.y + (r.h - lh) / 2, t,
                             canvas.color(theme.fg), px, 96, false);
    }

    bool Toggle::handle_key(char ascii) noexcept {
        if (ascii == ' ' || ascii == '\r') {
            toggle();
            return true;
        }
        return false;
    }

}  // namespace hype::ui
