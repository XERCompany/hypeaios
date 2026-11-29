#include "kernel/ui/widgets/accordion.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    bool Accordion::add_section(hcpp::StringView title, Widget* content) noexcept {
        if (count_ >= max_sections) return false;
        hcpp::u32 n = title.size() < 31 ? static_cast<hcpp::u32>(title.size()) : 31;
        for (hcpp::u32 i = 0; i < n; ++i) titles_[count_][i] = title[i];
        titles_[count_][n] = '\0';
        content_[count_] = content;
        if (content != nullptr) add_child(content);
        ++count_;
        return true;
    }

    hcpp::size_t Accordion::section_count() const noexcept { return count_; }

    void Accordion::set_open(hcpp::u32 index, bool open) noexcept {
        if (index >= count_) return;
        if (open && single_) {
            for (hcpp::u32 i = 0; i < count_; ++i) open_[i] = false;
        }
        open_[index] = open;
        if (content_[index] != nullptr) content_[index]->set_visible(open);
    }

    bool Accordion::is_open(hcpp::u32 index) const noexcept {
        return index < count_ && open_[index];
    }

    void Accordion::set_single(bool single) noexcept { single_ = single; }

    Rect Accordion::header_rect(hcpp::u32 index) const noexcept {
        Rect r = bounds();
        hcpp::i32 y = r.y;
        for (hcpp::u32 i = 0; i < index && i < count_; ++i) {
            y += header_h;
            if (open_[i] && content_[i] != nullptr) {
                y += content_[i]->preferred_size().height > 0
                         ? content_[i]->preferred_size().height : 80;
            }
        }
        return Rect{r.x, y, r.w, header_h};
    }

    Size Accordion::measure(Size available) noexcept {
        hcpp::i32 h = 0;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            h += header_h;
            if (open_[i]) h += 80;
        }
        return Size{available.width > 0 ? available.width : 240, h};
    }

    void Accordion::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 y = rect.y;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            y += header_h;
            if (content_[i] == nullptr) continue;
            if (open_[i]) {
                const hcpp::i32 ch = content_[i]->preferred_size().height > 0
                                         ? content_[i]->preferred_size().height : 80;
                content_[i]->set_visible(true);
                content_[i]->layout_tree(Rect{rect.x + 8, y, rect.w - 16, ch});
                y += ch;
            } else {
                content_[i]->set_visible(false);
            }
        }
    }

    void Accordion::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        for (hcpp::u32 i = 0; i < count_; ++i) {
            const Rect hr = header_rect(i);
            // bottom hairline per shadcn border-b rows
            canvas.fill_rect(Rect{hr.x, hr.y + hr.h - 1, hr.w, 1},
                             canvas.color(theme.border));
            if (!hype::font::hypefont_ready()) continue;
            hcpp::u32 tl = 0;
            while (titles_[i][tl] != '\0') ++tl;
            const hcpp::StringView tv{titles_[i], tl};
            draw_text_sdf_styled(canvas, hr.x + 4, hr.y + 12, tv,
                                 canvas.color(theme.fg), 14, 96, false);
            // chevron — rotated down when open, right when closed
            const hcpp::i32 cx = hr.x + hr.w - 18;
            const hcpp::i32 cy = hr.y + hr.h / 2;
            const hcpp::u32 ch = canvas.color(theme.muted_fg);
            if (open_[i]) {
                canvas.draw_line(cx - 5, cy + 2, cx, cy + 7, ch);
                canvas.draw_line(cx, cy + 7, cx + 5, cy + 2, ch);
            } else {
                canvas.draw_line(cx - 5, cy - 2, cx, cy + 3, ch);
                canvas.draw_line(cx, cy + 3, cx + 5, cy - 2, ch);
            }
        }
    }

    bool Accordion::handle_key(char ascii) noexcept {
        if (ascii == '\r' || ascii == ' ') {
            set_open(focused_, !is_open(focused_));
            return true;
        }
        if (ascii == 'j' && focused_ + 1 < count_) { ++focused_; return true; }
        if (ascii == 'k' && focused_ > 0) { --focused_; return true; }
        return false;
    }

}  // namespace hype::ui
