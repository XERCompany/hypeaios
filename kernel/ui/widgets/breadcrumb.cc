#include "kernel/ui/widgets/breadcrumb.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    bool Breadcrumb::add_item(hcpp::StringView label) noexcept {
        if (count_ >= max_items) return false;
        hcpp::u32 n = label.size() < 23 ? static_cast<hcpp::u32>(label.size()) : 23;
        for (hcpp::u32 i = 0; i < n; ++i) items_[count_][i] = label[i];
        items_[count_][n] = '\0';
        ++count_;
        return true;
    }

    hcpp::size_t Breadcrumb::item_count() const noexcept { return count_; }
    void Breadcrumb::clear() noexcept { count_ = 0; }

    hcpp::i32 Breadcrumb::item_at(hcpp::i32 x) const noexcept {
        const Rect r = bounds();
        hcpp::i32 cx = r.x;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            const hcpp::i32 iw = widths_[i] + 8;
            if (x >= cx && x < cx + iw) return static_cast<hcpp::i32>(i);
            cx += iw + 14;  // separator advance
        }
        return -1;
    }

    Size Breadcrumb::measure(Size) noexcept {
        return Size{200, 24};
    }

    void Breadcrumb::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        if (!hype::font::hypefont_ready()) return;
        const Rect r = bounds();
        const hcpp::u32 px = 13;
        hcpp::i32 x = r.x;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            hcpp::u32 n = 0;
            while (items_[i][n] != '\0') ++n;
            const hcpp::StringView tv{items_[i], n};
            const bool last = i + 1 == count_;
            widths_[i] = text_sdf_measure(tv, px);
            draw_text_sdf_styled(canvas, x, r.y + 4, tv,
                                 canvas.color(last ? theme.fg : theme.muted_fg),
                                 px, 96, false);
            x += widths_[i] + 8;
            if (!last) {
                draw_text_sdf_styled(canvas, x, r.y + 4,
                                     hcpp::StringView{"/", 1},
                                     canvas.color(theme.muted_fg), px, 96, false);
                x += 14;
            }
        }
    }

}  // namespace hype::ui
