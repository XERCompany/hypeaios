#include "kernel/ui/widgets/card.h"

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

    void Card::set_title(hcpp::StringView title) noexcept {
        copy_into(title_, sizeof(title_), title);
    }

    void Card::set_description(hcpp::StringView description) noexcept {
        copy_into(description_, sizeof(description_), description);
    }

    Size Card::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 320, 160};
    }

    void Card::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        // content slot: below the header block, inset by shadcn p-6
        hcpp::i32 y = rect.y + 24 + 20;  // pad + title
        if (description_[0] != '\0') y += 18;
        y += 12;
        for (hcpp::u32 i = 0; i < child_count(); ++i) {
            Widget* c = child_at(i);
            if (c == nullptr || !c->is_visible()) continue;
            const Size pref = c->preferred_size();
            const hcpp::i32 ch = pref.height > 0 ? pref.height : 60;
            c->layout_tree(Rect{rect.x + 24, y, rect.w - 48, ch});
            y += ch + 8;
        }
    }

    void Card::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rounded_rect(r, 12, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 12, canvas.color(theme.border));
        if (!hype::font::hypefont_ready()) return;
        if (title_[0] != '\0') {
            hcpp::u32 n = 0;
            while (title_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 24, r.y + 20,
                                 hcpp::StringView{title_, n},
                                 canvas.color(theme.fg), 16, 96, false);
        }
        if (description_[0] != '\0') {
            hcpp::u32 n = 0;
            while (description_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 24, r.y + 42,
                                 hcpp::StringView{description_, n},
                                 canvas.color(theme.muted_fg), 13, 96, false);
        }
    }

}  // namespace hype::ui
