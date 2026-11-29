#include "kernel/ui/widgets/buttongroup.h"

#include "kernel/ui/theme.h"

namespace hype::ui {

    bool ButtonGroup::add_button(Widget* button) noexcept {
        return add_child(button);
    }

    Size ButtonGroup::measure(Size) noexcept {
        hcpp::i32 w = 0;
        hcpp::i32 h = 0;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            const Size p = child_at(i)->preferred_size();
            w += p.width > 0 ? p.width : 80;
            const hcpp::i32 ph = p.height > 0 ? p.height : 36;
            if (ph > h) h = ph;
        }
        return Size{w, h};
    }

    void ButtonGroup::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 x = rect.x;
        const hcpp::i32 n = static_cast<hcpp::i32>(child_count());
        if (n == 0) return;
        const hcpp::i32 each = rect.w / n;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            child_at(i)->layout_tree(Rect{x, rect.y, each, rect.h});
            x += each;
        }
    }

    void ButtonGroup::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.stroke_rounded_rect(r, 8, canvas.color(theme.border_strong));
        // joint separators
        const hcpp::i32 n = static_cast<hcpp::i32>(child_count());
        if (n < 2) return;
        const hcpp::i32 each = r.w / n;
        for (hcpp::i32 i = 1; i < n; ++i) {
            canvas.fill_rect(Rect{r.x + i * each, r.y + 4, 1, r.h - 8},
                             canvas.color(theme.border_strong));
        }
    }

}  // namespace hype::ui
