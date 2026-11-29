#include "kernel/ui/widgets/pagination.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    void Pagination::set_pages(hcpp::u32 count) noexcept {
        pages_ = count == 0 ? 1 : count;
        if (current_ > pages_) current_ = pages_;
    }

    hcpp::u32 Pagination::pages() const noexcept { return pages_; }

    void Pagination::set_current(hcpp::u32 page) noexcept {
        if (page >= 1 && page <= pages_) current_ = page;
    }

    hcpp::u32 Pagination::current() const noexcept { return current_; }

    hcpp::u32 Pagination::hit(hcpp::i32 x) const noexcept {
        const Rect r = bounds();
        hcpp::i32 cx = r.x + 64;  // skip prev
        for (hcpp::u32 p = 1; p <= pages_ && p <= 10; ++p) {
            if (x >= cx && x < cx + 32) return p;
            cx += 36;
        }
        return 0;
    }

    Size Pagination::measure(Size) noexcept { return Size{360, 36}; }

    void Pagination::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (!hype::font::hypefont_ready()) return;
        // prev / next labels
        draw_text_sdf_styled(canvas, r.x, r.y + 10,
                             hcpp::StringView{"< Prev", 6},
                             canvas.color(current_ > 1 ? theme.fg : theme.muted_fg),
                             13, 96, false);
        const hcpp::i32 nx = r.x + r.w - 56;
        draw_text_sdf_styled(canvas, nx, r.y + 10,
                             hcpp::StringView{"Next >", 6},
                             canvas.color(current_ < pages_ ? theme.fg
                                                            : theme.muted_fg),
                             13, 96, false);
        hcpp::i32 x = r.x + 64;
        for (hcpp::u32 p = 1; p <= pages_ && p <= 10; ++p) {
            if (p == current_) {
                canvas.fill_rounded_rect(Rect{x, r.y + 2, 32, r.h - 4}, 6,
                                         canvas.color(theme.accent_soft));
                canvas.stroke_rounded_rect(Rect{x, r.y + 2, 32, r.h - 4}, 6,
                                           canvas.color(theme.accent));
            }
            char num[3] = {};
            hcpp::u32 nl = 1;
            if (p < 10) { num[0] = static_cast<char>('0' + p); num[1] = '\0'; }
            else { num[0] = '1'; num[1] = static_cast<char>('0' + p - 10); num[2] = '\0'; nl = 2; }
            draw_text_sdf_styled(canvas, x + 16 - static_cast<hcpp::i32>(nl) * 4,
                                 r.y + 10, hcpp::StringView{num, nl},
                                 canvas.color(theme.fg), 13, 96, false);
            x += 36;
        }
    }

}  // namespace hype::ui
