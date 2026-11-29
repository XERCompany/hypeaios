#include "kernel/ui/widgets/hovercard.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    namespace {
        void copy_into(char* dst, hcpp::u32 cap, hcpp::StringView sv) noexcept {
            hcpp::u32 n = sv.size() < cap - 1 ? static_cast<hcpp::u32>(sv.size())
                                              : cap - 1;
            for (hcpp::u32 i = 0; i < n; ++i) dst[i] = sv[i];
            dst[n] = '\0';
        }
    }

    void HoverCard::set_title(hcpp::StringView title) noexcept {
        copy_into(title_, sizeof(title_), title);
    }

    void HoverCard::set_body(hcpp::StringView body) noexcept {
        copy_into(body_, sizeof(body_), body);
    }

    void HoverCard::set_open(bool open) noexcept {
        open_ = open;
        set_visible(open);
    }

    bool HoverCard::open() const noexcept { return open_; }

    Size HoverCard::measure(Size) noexcept { return Size{260, 88}; }

    void HoverCard::paint(Canvas& canvas) noexcept {
        if (!open_) return;
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rect_alpha(Rect{r.x + 3, r.y + 4, r.w, r.h},
                               canvas.color(0x000000), 70);
        canvas.fill_rounded_rect(r, 8, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 8, canvas.color(theme.border_strong));
        if (!hype::font::hypefont_ready()) return;
        if (title_[0] != '\0') {
            hcpp::u32 n = 0;
            while (title_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 12, r.y + 10,
                                 hcpp::StringView{title_, n},
                                 canvas.color(theme.fg), 13, 96, false);
        }
        if (body_[0] != '\0') {
            hcpp::u32 n = 0;
            while (body_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 12, r.y + 32,
                                 hcpp::StringView{body_, n},
                                 canvas.color(theme.muted_fg), 12, 96, false);
        }
    }

}  // namespace hype::ui
