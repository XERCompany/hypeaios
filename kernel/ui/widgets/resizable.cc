#include "kernel/ui/widgets/resizable.h"

#include "kernel/ui/theme.h"

namespace hype::ui {

    void Resizable::set_panes(Widget* leading, Widget* trailing) noexcept {
        leading_ = leading;
        trailing_ = trailing;
        if (leading != nullptr) add_child(leading);
        if (trailing != nullptr) add_child(trailing);
    }

    void Resizable::set_ratio(hcpp::u32 per_mille) noexcept {
        ratio_ = per_mille > 1000 ? 1000 : per_mille;
    }

    hcpp::u32 Resizable::ratio() const noexcept { return ratio_; }

    Rect Resizable::gutter_rect() const noexcept {
        const Rect r = bounds();
        const hcpp::i32 gx = r.x + r.w * static_cast<hcpp::i32>(ratio_) / 1000;
        return Rect{gx - 3, r.y, 7, r.h};
    }

    void Resizable::drag_to(hcpp::i32 x) noexcept {
        const Rect r = bounds();
        if (r.w <= 0) return;
        hcpp::i32 rel = x - r.x;
        if (rel < 40) rel = 40;
        if (rel > r.w - 40) rel = r.w - 40;
        ratio_ = static_cast<hcpp::u32>(rel * 1000 / r.w);
    }

    Size Resizable::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 480,
                    available.height > 0 ? available.height : 240};
    }

    void Resizable::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        const hcpp::i32 gx = rect.w * static_cast<hcpp::i32>(ratio_) / 1000;
        if (leading_ != nullptr) {
            leading_->layout_tree(Rect{rect.x, rect.y, gx - 3, rect.h});
        }
        if (trailing_ != nullptr) {
            trailing_->layout_tree(Rect{rect.x + gx + 4, rect.y,
                                        rect.w - gx - 4, rect.h});
        }
    }

    void Resizable::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect g = gutter_rect();
        canvas.fill_rect(Rect{g.x + 3, g.y, 1, g.h},
                         canvas.color(theme.border_strong));
        // grabber dots in the middle
        const hcpp::i32 my = g.y + g.h / 2;
        for (hcpp::i32 i = -2; i <= 2; ++i) {
            canvas.fill_rect(Rect{g.x + 2, my + i * 6, 3, 3},
                             canvas.color(theme.muted_fg));
        }
    }

}  // namespace hype::ui
