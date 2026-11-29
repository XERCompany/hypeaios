#include "kernel/ui/widgets/drawer.h"

#include "kernel/ui/theme.h"

namespace hype::ui {

    void Drawer::set_open(bool open) noexcept {
        open_ = open;
        set_visible(open);
    }

    bool Drawer::open() const noexcept { return open_; }

    Size Drawer::measure(Size available) noexcept {
        return Size{available.width, 300};
    }

    void Drawer::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 y = rect.y + 32;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            Widget* c = child_at(i);
            if (!c->is_visible()) continue;
            const Size pref = c->preferred_size();
            const hcpp::i32 ch = pref.height > 0 ? pref.height : 48;
            c->layout_tree(Rect{rect.x + 24, y, rect.w - 48, ch});
            y += ch + 10;
        }
    }

    void Drawer::paint(Canvas& canvas) noexcept {
        if (!open_) return;
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rounded_rect(r, 16, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 16, canvas.color(theme.border_strong));
        // drag pill — shadcn mx-auto h-2 w-24 rounded-full muted
        canvas.fill_rounded_rect(Rect{r.x + r.w / 2 - 48, r.y + 10, 96, 6}, 3,
                                 canvas.color(theme.muted));
    }

}  // namespace hype::ui
