#include "kernel/ui/widgets/carousel.h"

#include "kernel/ui/theme.h"

namespace hype::ui {

    bool Carousel::add_slide(Widget* slide) noexcept { return add_child(slide); }

    void Carousel::set_index(hcpp::u32 index) noexcept {
        if (index < child_count()) index_ = index;
    }

    hcpp::u32 Carousel::index() const noexcept { return index_; }
    hcpp::u32 Carousel::count() const noexcept { return child_count(); }

    void Carousel::next() noexcept {
        if (index_ + 1 < child_count()) ++index_;
    }

    void Carousel::prev() noexcept {
        if (index_ != 0) --index_;
    }

    Size Carousel::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 320, 180};
    }

    void Carousel::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            Widget* c = child_at(i);
            c->set_visible(i == index_);
            if (i == index_) {
                c->layout_tree(Rect{rect.x + 24, rect.y, rect.w - 48, rect.h - 28});
            }
        }
    }

    void Carousel::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        const hcpp::u32 ch = canvas.color(theme.muted_fg);
        // chevrons
        canvas.draw_line(r.x + 10, r.y + r.h / 2 - 8, r.x + 4, r.y + r.h / 2, ch);
        canvas.draw_line(r.x + 4, r.y + r.h / 2, r.x + 10, r.y + r.h / 2 + 8, ch);
        canvas.draw_line(r.x + r.w - 10, r.y + r.h / 2 - 8, r.x + r.w - 4,
                         r.y + r.h / 2, ch);
        canvas.draw_line(r.x + r.w - 4, r.y + r.h / 2, r.x + r.w - 10,
                         r.y + r.h / 2 + 8, ch);
        // dots
        const hcpp::u32 n = child_count();
        if (n == 0) return;
        hcpp::i32 dx = r.x + r.w / 2 - static_cast<hcpp::i32>(n) * 8;
        for (hcpp::u32 i = 0; i < n; ++i) {
            canvas.fill_circle(dx + 4, r.y + r.h - 14, 3,
                               canvas.color(i == index_ ? theme.accent
                                                        : theme.border_strong));
            dx += 16;
        }
    }

    bool Carousel::handle_key(char ascii) noexcept {
        if (ascii == 'h' || ascii == '<') { prev(); return true; }
        if (ascii == 'l' || ascii == '>') { next(); return true; }
        return false;
    }

}  // namespace hype::ui
