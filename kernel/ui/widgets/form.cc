#include "kernel/ui/widgets/form.h"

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

    void Form::set_label(hcpp::StringView label) noexcept {
        copy_into(label_, sizeof(label_), label);
    }

    void Form::set_description(hcpp::StringView description) noexcept {
        copy_into(description_, sizeof(description_), description);
    }

    void Form::set_error(hcpp::StringView error) noexcept {
        copy_into(error_, sizeof(error_), error);
    }

    bool Form::invalid() const noexcept { return error_[0] != '\0'; }

    void Form::set_control(Widget* control) noexcept {
        control_ = control;
        if (control != nullptr) add_child(control);
    }

    Size Form::measure(Size available) noexcept {
        hcpp::i32 h = 22 + 36 + 4;  // label + control + gap
        if (description_[0] != '\0') h += 16;
        if (invalid()) h += 16;
        return Size{available.width > 0 ? available.width : 280, h};
    }

    void Form::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        if (control_ != nullptr) {
            control_->layout_tree(Rect{rect.x, rect.y + 22, rect.w, 36});
        }
    }

    void Form::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        if (!hype::font::hypefont_ready()) return;
        const Rect r = bounds();
        if (label_[0] != '\0') {
            hcpp::u32 n = 0;
            while (label_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x, r.y + 4,
                                 hcpp::StringView{label_, n},
                                 canvas.color(invalid() ? 0xFF5555u : theme.fg),
                                 13, 96, false);
        }
        hcpp::i32 y = r.y + 22 + 36 + 4;
        if (description_[0] != '\0') {
            hcpp::u32 n = 0;
            while (description_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x, y,
                                 hcpp::StringView{description_, n},
                                 canvas.color(theme.muted_fg), 12, 96, false);
            y += 16;
        }
        if (invalid()) {
            hcpp::u32 n = 0;
            while (error_[n] != '\0') ++n;
            draw_text_sdf_styled(canvas, r.x, y,
                                 hcpp::StringView{error_, n},
                                 canvas.color(0xFF5555u), 12, 96, false);
        }
    }

}  // namespace hype::ui
