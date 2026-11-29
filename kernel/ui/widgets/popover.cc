#include "kernel/ui/widgets/popover.h"

#include "kernel/ui/theme.h"

namespace hype::ui {

    void Popover::set_open(bool open) noexcept {
        open_ = open;
        set_visible(open);
    }

    bool Popover::open() const noexcept { return open_; }
    void Popover::set_anchor_below(bool below) noexcept { below_ = below; }

    Size Popover::measure(Size) noexcept { return Size{240, 120}; }

    void Popover::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 y = rect.y + 12;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            Widget* c = child_at(i);
            if (!c->is_visible()) continue;
            const Size pref = c->preferred_size();
            const hcpp::i32 ch = pref.height > 0 ? pref.height : 40;
            c->layout_tree(Rect{rect.x + 12, y, rect.w - 24, ch});
            y += ch + 8;
        }
    }

    void Popover::paint(Canvas& canvas) noexcept {
        if (!open_) return;
        const Theme& theme = theme_active();
        const Rect r = bounds();
        // shadow hint
        canvas.fill_rect_alpha(Rect{r.x + 3, r.y + 4, r.w, r.h},
                               canvas.color(0x000000), 70);
        canvas.fill_rounded_rect(r, 8, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 8, canvas.color(theme.border_strong));
        // arrow nub
        const hcpp::i32 ax = r.x + r.w / 2;
        const hcpp::u32 fill = canvas.color(theme.card);
        if (below_) {
            canvas.draw_line(ax - 5, r.y, ax, r.y - 5, fill);
            canvas.draw_line(ax, r.y - 5, ax + 5, r.y, fill);
        } else {
            canvas.draw_line(ax - 5, r.y + r.h - 1, ax, r.y + r.h + 4, fill);
            canvas.draw_line(ax, r.y + r.h + 4, ax + 5, r.y + r.h - 1, fill);
        }
    }

}  // namespace hype::ui
