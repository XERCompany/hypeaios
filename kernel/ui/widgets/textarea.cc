#include "kernel/ui/widgets/textarea.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    void Textarea::set_placeholder(hcpp::StringView placeholder) noexcept {
        hcpp::u32 n = placeholder.size() < sizeof(placeholder_) - 1
                          ? static_cast<hcpp::u32>(placeholder.size())
                          : static_cast<hcpp::u32>(sizeof(placeholder_) - 1);
        for (hcpp::u32 i = 0; i < n; ++i) placeholder_[i] = placeholder[i];
        placeholder_[n] = '\0';
    }

    hcpp::StringView Textarea::text() const noexcept {
        return hcpp::StringView{text_, len_};
    }

    hcpp::u32 Textarea::length() const noexcept { return len_; }
    void Textarea::clear() noexcept { len_ = 0; text_[0] = '\0'; }
    void Textarea::set_focused(bool focused) noexcept { focused_ = focused; }
    bool Textarea::focused() const noexcept { return focused_; }

    Size Textarea::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 280, 96};
    }

    void Textarea::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rounded_rect(r, 8, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 8,
            canvas.color(focused_ ? theme.accent : theme.border_strong));
        if (!hype::font::hypefont_ready()) return;
        const hcpp::u32 px = 13;
        if (len_ == 0) {
            hcpp::u32 n = 0;
            while (placeholder_[n] != '\0') ++n;
            if (n != 0) {
                draw_text_sdf_styled(canvas, r.x + 10, r.y + 8,
                                     hcpp::StringView{placeholder_, n},
                                     canvas.color(theme.muted_fg), px, 96, false);
            }
            return;
        }
        // naive word-free wrap: fixed-width character flow
        const hcpp::i32 chars_per_row = (r.w - 20) / 7;
        if (chars_per_row <= 0) return;
        hcpp::i32 row = 0;
        hcpp::i32 col = 0;
        hcpp::i32 max_rows = (r.h - 16) / 18;
        for (hcpp::u32 i = 0; i < len_ && row < max_rows; ++i) {
            const char c = text_[i];
            if (c == '\n' || col >= chars_per_row) {
                ++row;
                col = 0;
                if (c == '\n') continue;
            }
            if (row >= max_rows) break;
            draw_text_sdf_styled(canvas, r.x + 10 + col * 7, r.y + 8 + row * 18,
                                 hcpp::StringView{&text_[i], 1},
                                 canvas.color(theme.fg), px, 96, false);
            ++col;
        }
        if (focused_ && row < max_rows) {
            canvas.fill_rect(Rect{r.x + 10 + col * 7 + 1, r.y + 8 + row * 18,
                                  2, 16},
                             canvas.color(theme.accent));
        }
    }

    bool Textarea::handle_key(char ascii) noexcept {
        if (!focused_) return false;
        if (ascii == '\b') {
            if (len_ != 0) text_[--len_] = '\0';
            return true;
        }
        if (len_ + 1 >= capacity) return true;
        text_[len_++] = ascii;
        text_[len_] = '\0';
        return true;
    }

}  // namespace hype::ui
