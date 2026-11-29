#include "kernel/ui/widgets/alertdialog.h"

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

    void AlertDialog::set_title(hcpp::StringView title) noexcept {
        copy_into(title_, sizeof(title_), title);
    }

    void AlertDialog::set_description(hcpp::StringView description) noexcept {
        copy_into(description_, sizeof(description_), description);
    }

    void AlertDialog::set_labels(hcpp::StringView cancel,
                                 hcpp::StringView action) noexcept {
        copy_into(cancel_, sizeof(cancel_), cancel);
        copy_into(action_, sizeof(action_), action);
    }

    void AlertDialog::set_open(bool open) noexcept {
        open_ = open;
        set_visible(open);
        if (open) result_ = Result::None;
    }

    bool AlertDialog::open() const noexcept { return open_; }

    AlertDialog::Result AlertDialog::take_result() noexcept {
        const Result r = result_;
        result_ = Result::None;
        return r;
    }

    Rect AlertDialog::cancel_rect() const noexcept {
        const Rect r = bounds();
        return Rect{r.x + r.w - 32 - 96 - 12 - 88, r.y + r.h - 52, 88, 36};
    }

    Rect AlertDialog::action_rect() const noexcept {
        const Rect r = bounds();
        return Rect{r.x + r.w - 32 - 96, r.y + r.h - 52, 96, 36};
    }

    Size AlertDialog::measure(Size) noexcept { return Size{400, 180}; }

    void AlertDialog::paint(Canvas& canvas) noexcept {
        if (!open_) return;
        const Theme& theme = theme_active();
        const Rect r = bounds();
        canvas.fill_rect_alpha(Rect{r.x + 4, r.y + 5, r.w, r.h},
                               canvas.color(0x000000), 90);
        canvas.fill_rounded_rect(r, 12, canvas.color(theme.card));
        canvas.stroke_rounded_rect(r, 12, canvas.color(theme.border_strong));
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
            draw_text_sdf_styled(canvas, r.x + 24, r.y + 48,
                                 hcpp::StringView{description_, n},
                                 canvas.color(theme.muted_fg), 13, 96, false);
        }
        // cancel ghost / action destructive-accent
        const Rect cr = cancel_rect();
        const Rect ar = action_rect();
        canvas.stroke_rounded_rect(cr, 8, canvas.color(theme.border_strong));
        canvas.fill_rounded_rect(ar, 8, canvas.color(theme.accent));
        hcpp::u32 cn = 0;
        while (cancel_[cn] != '\0') ++cn;
        const hcpp::i32 cw = text_sdf_measure(hcpp::StringView{cancel_, cn}, 13);
        draw_text_sdf_styled(canvas, cr.x + (cr.w - cw) / 2, cr.y + 10,
                             hcpp::StringView{cancel_, cn},
                             canvas.color(theme.fg), 13, 96, false);
        hcpp::u32 an = 0;
        while (action_[an] != '\0') ++an;
        const hcpp::i32 aw = text_sdf_measure(hcpp::StringView{action_, an}, 13);
        draw_text_sdf_styled(canvas, ar.x + (ar.w - aw) / 2, ar.y + 10,
                             hcpp::StringView{action_, an},
                             canvas.color(theme.primary_fg), 13, 96, false);
    }

    bool AlertDialog::handle_key(char ascii) noexcept {
        if (!open_) return false;
        if (ascii == 27) {  // esc — cancel
            result_ = Result::Cancel;
            set_open(false);
            return true;
        }
        if (ascii == '\r') {
            result_ = Result::Action;
            set_open(false);
            return true;
        }
        return true;  // modal: swallow everything
    }

}  // namespace hype::ui
