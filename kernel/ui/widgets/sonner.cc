#include "kernel/ui/widgets/sonner.h"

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

    bool Sonner::push(hcpp::StringView title, hcpp::StringView description,
                      hcpp::u32 now_tick) noexcept {
        if (count_ >= max_toasts) {
            // drop the oldest — sonner clamps the stack
            for (hcpp::u32 i = 1; i < count_; ++i) {
                for (hcpp::u32 k = 0; k < 40; ++k) titles_[i - 1][k] = titles_[i][k];
                for (hcpp::u32 k = 0; k < 80; ++k) descs_[i - 1][k] = descs_[i][k];
                born_[i - 1] = born_[i];
            }
            --count_;
        }
        copy_into(titles_[count_], 40, title);
        copy_into(descs_[count_], 80, description);
        born_[count_] = now_tick;
        ++count_;
        return true;
    }

    void Sonner::tick(hcpp::u32 now_tick) noexcept {
        while (count_ != 0 && now_tick - born_[0] > lifetime_ticks) {
            for (hcpp::u32 i = 1; i < count_; ++i) {
                for (hcpp::u32 k = 0; k < 40; ++k) titles_[i - 1][k] = titles_[i][k];
                for (hcpp::u32 k = 0; k < 80; ++k) descs_[i - 1][k] = descs_[i][k];
                born_[i - 1] = born_[i];
            }
            --count_;
        }
    }

    hcpp::size_t Sonner::visible_count() const noexcept { return count_; }

    Size Sonner::measure(Size) noexcept { return Size{320, 80}; }

    void Sonner::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (!hype::font::hypefont_ready()) return;
        hcpp::i32 y = r.y;
        for (hcpp::u32 i = 0; i < count_; ++i) {
            const Rect tr{r.x, y, r.w, 68};
            canvas.fill_rect_alpha(Rect{tr.x + 3, tr.y + 4, tr.w, tr.h},
                                   canvas.color(0x000000), 80);
            canvas.fill_rounded_rect(tr, 10, canvas.color(theme.card));
            canvas.stroke_rounded_rect(tr, 10, canvas.color(theme.border_strong));
            hcpp::u32 tn = 0;
            while (titles_[i][tn] != '\0') ++tn;
            if (tn != 0) {
                draw_text_sdf_styled(canvas, tr.x + 14, tr.y + 10,
                                     hcpp::StringView{titles_[i], tn},
                                     canvas.color(theme.fg), 14, 96, false);
            }
            hcpp::u32 dn = 0;
            while (descs_[i][dn] != '\0') ++dn;
            if (dn != 0) {
                draw_text_sdf_styled(canvas, tr.x + 14, tr.y + 34,
                                     hcpp::StringView{descs_[i], dn},
                                     canvas.color(theme.muted_fg), 12, 96, false);
            }
            y += 78;
        }
    }

}  // namespace hype::ui
