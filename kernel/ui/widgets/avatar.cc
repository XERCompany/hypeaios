#include "kernel/ui/widgets/avatar.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    Avatar::Avatar(hcpp::StringView name) noexcept { set_name(name); }

    void Avatar::set_name(hcpp::StringView name) noexcept {
        hcpp::u32 n = name.size() < sizeof(name_) - 1
                          ? static_cast<hcpp::u32>(name.size())
                          : static_cast<hcpp::u32>(sizeof(name_) - 1);
        for (hcpp::u32 i = 0; i < n; ++i) name_[i] = name[i];
        name_[n] = '\0';
    }

    hcpp::StringView Avatar::name() const noexcept {
        hcpp::u32 n = 0;
        while (name_[n] != '\0') ++n;
        return hcpp::StringView{name_, n};
    }

    void Avatar::set_ring(bool ring) noexcept { ring_ = ring; }
    bool Avatar::ring() const noexcept { return ring_; }

    Size Avatar::measure(Size) noexcept { return Size{36, 36}; }

    void Avatar::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        const hcpp::i32 rad = (r.w < r.h ? r.w : r.h) / 2;
        const hcpp::i32 cx = r.x + r.w / 2;
        const hcpp::i32 cy = r.y + r.h / 2;
        canvas.fill_circle(cx, cy, rad, canvas.color(theme.accent_soft));
        canvas.stroke_circle(cx, cy, rad, canvas.color(theme.border_strong));
        if (ring_) {
            canvas.stroke_circle(cx, cy, rad + 2, canvas.color(theme.accent));
        }
        // monogram: first two uppercase letters of the name
        char mono[3] = {'\0', '\0', '\0'};
        hcpp::u32 got = 0;
        for (hcpp::u32 i = 0; name_[i] != '\0' && got < 2; ++i) {
            char c = name_[i];
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            if (c >= 'A' && c <= 'Z') mono[got++] = c;
        }
        if (got == 0 || !hype::font::hypefont_ready()) return;
        const hcpp::u32 px = static_cast<hcpp::u32>(rad);
        const hcpp::StringView mv{mono, got};
        const hcpp::i32 tw = text_sdf_measure(mv, px);
        const hcpp::i32 lh = static_cast<hcpp::i32>(
            hype::font::text_line_height(px));
        draw_text_sdf_styled(canvas, cx - tw / 2, cy - lh / 2, mv,
                             canvas.color(theme.accent), px, 96, false);
    }

}  // namespace hype::ui
