#include "kernel/ui/widgets/sidebar.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    bool Sidebar::add_group(hcpp::StringView label) noexcept {
        if (group_count_ >= max_groups) return false;
        hcpp::u32 n = label.size() < 19 ? static_cast<hcpp::u32>(label.size()) : 19;
        for (hcpp::u32 i = 0; i < n; ++i) groups_[group_count_][i] = label[i];
        groups_[group_count_][n] = '\0';
        ++group_count_;
        return true;
    }

    bool Sidebar::add_item(hcpp::StringView label) noexcept {
        if (item_count_ >= max_items) return false;
        hcpp::u32 n = label.size() < 23 ? static_cast<hcpp::u32>(label.size()) : 23;
        for (hcpp::u32 i = 0; i < n; ++i) items_[item_count_][i] = label[i];
        items_[item_count_][n] = '\0';
        item_group_[item_count_] = static_cast<hcpp::u8>(
            group_count_ != 0 ? group_count_ - 1 : 0);
        ++item_count_;
        return true;
    }

    void Sidebar::set_active(hcpp::u32 index) noexcept {
        if (index < item_count_) active_ = index;
    }

    hcpp::u32 Sidebar::active() const noexcept { return active_; }

    void Sidebar::set_collapsed(bool collapsed) noexcept { collapsed_ = collapsed; }
    bool Sidebar::collapsed() const noexcept { return collapsed_; }

    hcpp::i32 Sidebar::item_at(hcpp::i32 y) const noexcept {
        const Rect r = bounds();
        hcpp::i32 row_y = r.y + 12;
        hcpp::u8 last_group = 0xFF;
        for (hcpp::u32 i = 0; i < item_count_; ++i) {
            if (item_group_[i] != last_group) {
                row_y += 26;  // group label row
                last_group = item_group_[i];
            }
            if (y >= row_y && y < row_y + 32) return static_cast<hcpp::i32>(i);
            row_y += 32;
        }
        return -1;
    }

    Size Sidebar::measure(Size available) noexcept {
        return Size{collapsed_ ? 56 : 240, available.height};
    }

    void Sidebar::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rect(r, canvas.color(theme.card));
        canvas.fill_rect(Rect{r.x + r.w - 1, r.y, 1, r.h},
                         canvas.color(theme.border));
        if (!hype::font::hypefont_ready()) return;
        hcpp::i32 y = r.y + 12;
        hcpp::u8 last_group = 0xFF;
        for (hcpp::u32 i = 0; i < item_count_; ++i) {
            if (item_group_[i] != last_group) {
                if (!collapsed_) {
                    hcpp::u32 n = 0;
                    while (groups_[item_group_[i]][n] != '\0') ++n;
                    draw_text_sdf_styled(canvas, r.x + 14, y + 8,
                        hcpp::StringView{groups_[item_group_[i]], n},
                        canvas.color(theme.muted_fg), 11, 96, false);
                }
                y += 26;
                last_group = item_group_[i];
            }
            if (i == active_) {
                canvas.fill_rounded_rect(Rect{r.x + 6, y, r.w - 12, 32}, 6,
                                         canvas.color(theme.accent_soft));
            }
            if (!collapsed_) {
                hcpp::u32 n = 0;
                while (items_[i][n] != '\0') ++n;
                draw_text_sdf_styled(canvas, r.x + 14, y + 8,
                                     hcpp::StringView{items_[i], n},
                                     canvas.color(theme.fg), 13, 96, false);
            } else {
                // collapsed: first letter monogram centered
                hcpp::StringView first{items_[i], 1};
                draw_text_sdf_styled(canvas, r.x + r.w / 2 - 4, y + 8, first,
                                     canvas.color(theme.fg), 13, 96, false);
            }
            y += 32;
        }
    }

}  // namespace hype::ui
