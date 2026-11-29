#include "kernel/ui/widgets/sheet.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    void Sheet::set_side(SheetSide side) noexcept { side_ = side; }
    SheetSide Sheet::side() const noexcept { return side_; }

    void Sheet::set_open(bool open) noexcept {
        open_ = open;
        set_visible(open);
    }

    bool Sheet::open() const noexcept { return open_; }

    void Sheet::set_title(hcpp::StringView title) noexcept {
        hcpp::u32 n = title.size() < sizeof(title_) - 1
                          ? static_cast<hcpp::u32>(title.size())
                          : static_cast<hcpp::u32>(sizeof(title_) - 1);
        for (hcpp::u32 i = 0; i < n; ++i) title_[i] = title[i];
        title_[n] = '\0';
    }

    Rect Sheet::panel_rect(hcpp::i32 screen_w, hcpp::i32 screen_h) const noexcept {
        switch (side_) {
            case SheetSide::Left:   return Rect{0, 0, 380, screen_h};
            case SheetSide::Right:  return Rect{screen_w - 380, 0, 380, screen_h};
            case SheetSide::Top:    return Rect{0, 0, screen_w, 260};
            case SheetSide::Bottom: return Rect{0, screen_h - 260, screen_w, 260};
        }
        return Rect{0, 0, 380, screen_h};
    }

    Size Sheet::measure(Size available) noexcept {
        return Size{available.width, available.height};
    }

    void Sheet::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 y = rect.y + 56;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            Widget* c = child_at(i);
            if (!c->is_visible()) continue;
            const Size pref = c->preferred_size();
            const hcpp::i32 ch = pref.height > 0 ? pref.height : 48;
            c->layout_tree(Rect{rect.x + 24, y, rect.w - 48, ch});
            y += ch + 10;
        }
    }

    void Sheet::paint(Canvas& canvas) noexcept {
        if (!open_) return;
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rect(r, canvas.color(theme.card));
        const hcpp::u32 edge = canvas.color(theme.border_strong);
        switch (side_) {
            case SheetSide::Left:
                canvas.fill_rect(Rect{r.x + r.w - 1, r.y, 1, r.h}, edge); break;
            case SheetSide::Right:
                canvas.fill_rect(Rect{r.x, r.y, 1, r.h}, edge); break;
            case SheetSide::Top:
                canvas.fill_rect(Rect{r.x, r.y + r.h - 1, r.w, 1}, edge); break;
            case SheetSide::Bottom:
                canvas.fill_rect(Rect{r.x, r.y, r.w, 1}, edge); break;
        }
        if (!hype::font::hypefont_ready()) return;
        if (title_[0] != '\0') {
            hcpp::u32 n = 0;
            while (title_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 24, r.y + 20,
                                 hcpp::StringView{title_, n},
                                 canvas.color(theme.fg), 16, 96, false);
        }
        // close x
        const hcpp::i32 cx = r.x + r.w - 32;
        const hcpp::i32 cy = r.y + 24;
        const hcpp::u32 xcol = canvas.color(theme.muted_fg);
        canvas.draw_line(cx, cy, cx + 10, cy + 10, xcol);
        canvas.draw_line(cx + 10, cy, cx, cy + 10, xcol);
    }

}  // namespace hype::ui
