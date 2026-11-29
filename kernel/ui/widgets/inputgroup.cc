#include "kernel/ui/widgets/inputgroup.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    TextInput& InputGroup::input() noexcept { return input_; }

    namespace {
        void copy_into(char* dst, hcpp::u32 cap, hcpp::StringView sv) noexcept {
            hcpp::u32 n = sv.size() < cap - 1 ? static_cast<hcpp::u32>(sv.size())
                                              : cap - 1;
            for (hcpp::u32 i = 0; i < n; ++i) dst[i] = sv[i];
            dst[n] = '\0';
        }
    }

    void InputGroup::set_prefix(hcpp::StringView text) noexcept {
        copy_into(prefix_, sizeof(prefix_), text);
    }

    void InputGroup::set_suffix(hcpp::StringView text) noexcept {
        copy_into(suffix_, sizeof(suffix_), text);
    }

    Size InputGroup::measure(Size available) noexcept {
        return Size{available.width > 0 ? available.width : 240, 36};
    }

    void InputGroup::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        hcpp::i32 inset_l = prefix_[0] != '\0' ? 34 : 8;
        hcpp::i32 inset_r = suffix_[0] != '\0' ? 40 : 8;
        input_.layout_tree(Rect{rect.x + inset_l, rect.y,
                                rect.w - inset_l - inset_r, rect.h});
    }

    void InputGroup::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.stroke_rounded_rect(r, 8, canvas.color(theme.border_strong));
        if (!hype::font::hypefont_ready()) return;
        if (prefix_[0] != '\0') {
            hcpp::u32 n = 0;
            while (prefix_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x + 8, r.y + 10,
                                 hcpp::StringView{prefix_, n},
                                 canvas.color(theme.muted_fg), 12, 96, false);
        }
        if (suffix_[0] != '\0') {
            hcpp::u32 n = 0;
            while (suffix_[n] != '\0') ++n;
            const hcpp::i32 tw = text_sdf_measure(hcpp::StringView{suffix_, n}, 12);
            draw_text_sdf_styled(canvas, r.x + r.w - tw - 8, r.y + 10,
                                 hcpp::StringView{suffix_, n},
                                 canvas.color(theme.muted_fg), 12, 96, false);
        }
    }

    bool InputGroup::handle_key(char ascii) noexcept {
        return input_.handle_key(ascii);
    }

}  // namespace hype::ui
