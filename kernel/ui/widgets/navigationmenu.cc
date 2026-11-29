#include "kernel/ui/widgets/navigationmenu.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    bool NavigationMenu::add_item(hcpp::StringView label) noexcept {
        if (count_ >= max_items) return false;
        hcpp::u32 n = label.size() < 19 ? static_cast<hcpp::u32>(label.size()) : 19;
        for (hcpp::u32 i = 0; i < n; ++i) items_[count_][i] = label[i];
        items_[count_][n] = '\0';
        ++count_;
        return true;
    }

    hcpp::size_t NavigationMenu::item_count() const noexcept { return count_; }

    void NavigationMenu::set_active(hcpp::u32 index) noexcept {
        if (index < count_) active_ = index;
    }

    hcpp::u32 NavigationMenu::active() const noexcept { return active_; }

    hcpp::i32 NavigationMenu::item_at(hcpp::i32 x) const noexcept {
        const Rect r = bounds();
        hcpp::i32 cx = r.x + 8;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            hcpp::u32 n = 0;
            while (items_[i][n] != '\0') ++n;
            hcpp::i32 iw = hype::font::hypefont_ready()
                               ? text_sdf_measure(hcpp::StringView{items_[i], n}, 13) + 34
                               : 60;
            if (x >= cx && x < cx + iw) return static_cast<hcpp::i32>(i);
            cx += iw + 8;
        }
        return -1;
    }

    Size NavigationMenu::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 320, 40};
    }

    void NavigationMenu::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (!hype::font::hypefont_ready()) return;
        hcpp::i32 x = r.x + 8;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            hcpp::u32 n = 0;
            while (items_[i][n] != '\0') ++n;
            const hcpp::StringView tv{items_[i], n};
            const hcpp::i32 tw = text_sdf_measure(tv, 13);
            const hcpp::i32 iw = tw + 34;
            if (i == active_) {
                canvas.fill_rounded_rect(Rect{x - 4, r.y + 4, iw, r.h - 8}, 6,
                                         canvas.color(theme.accent_soft));
            }
            draw_text_sdf_styled(canvas, x + 6, r.y + 12, tv,
                                 canvas.color(theme.fg), 13, 96, false);
            // chevron-down
            const hcpp::i32 cx = x + tw + 16;
            const hcpp::i32 cy = r.y + r.h / 2;
            const hcpp::u32 ch = canvas.color(theme.muted_fg);
            canvas.draw_line(cx - 4, cy - 2, cx, cy + 2, ch);
            canvas.draw_line(cx, cy + 2, cx + 4, cy - 2, ch);
            x += iw + 8;
        }
    }

}  // namespace hype::ui
