#include "kernel/ui/widgets/togglegroup.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    bool ToggleGroup::add_item(hcpp::StringView label) noexcept {
        if (count_ >= max_items) return false;
        hcpp::u32 n = label.size() < 19 ? static_cast<hcpp::u32>(label.size()) : 19;
        for (hcpp::u32 i = 0; i < n; ++i) items_[count_][i] = label[i];
        items_[count_][n] = '\0';
        ++count_;
        return true;
    }

    void ToggleGroup::set_multi(bool multi) noexcept { multi_ = multi; }
    bool ToggleGroup::multi() const noexcept { return multi_; }

    void ToggleGroup::press(hcpp::u32 index) noexcept {
        if (index >= count_) return;
        if (!multi_) {
            for (hcpp::u32 i = 0; i < count_; ++i) on_[i] = false;
            on_[index] = true;
        } else {
            on_[index] = !on_[index];
        }
    }

    bool ToggleGroup::is_on(hcpp::u32 index) const noexcept {
        return index < count_ && on_[index];
    }

    hcpp::u32 ToggleGroup::first_on() const noexcept {
        for (hcpp::u32 i = 0; i < count_; ++i) if (on_[i]) return i;
        return 0;
    }

    Size ToggleGroup::measure(Size) noexcept {
        return Size{static_cast<hcpp::i32>(count_) * 56, 32};
    }

    void ToggleGroup::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (count_ == 0) return;
        canvas.stroke_rounded_rect(r, 8, canvas.color(theme.border_strong));
        const hcpp::i32 each = r.w / static_cast<hcpp::i32>(count_);
        for (hcpp::u32 i = 0; i < count_; ++i) {
            const Rect ir{r.x + static_cast<hcpp::i32>(i) * each, r.y, each, r.h};
            if (on_[i]) {
                canvas.fill_rect_alpha(ir, canvas.color(theme.accent_soft), 150);
            }
            if (i != 0) {
                canvas.fill_rect(Rect{ir.x, ir.y + 4, 1, ir.h - 8},
                                 canvas.color(theme.border_strong));
            }
            if (!hype::font::hypefont_ready()) continue;
            hcpp::u32 n = 0;
            while (items_[i][n] != '\0') ++n;
            const hcpp::StringView tv{items_[i], n};
            const hcpp::u32 px = 12;
            const hcpp::i32 tw = text_sdf_measure(tv, px);
            draw_text_sdf_styled(canvas, ir.x + (ir.w - tw) / 2, ir.y + 9, tv,
                                 canvas.color(theme.fg), px, 96, false);
        }
    }

}  // namespace hype::ui
