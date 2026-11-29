#include "kernel/ui/widgets/calendar.h"

#include "kernel/font/hypefont.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

namespace hype::ui {

    namespace {
        bool leap(hcpp::u32 y) noexcept {
            return (y % 4u == 0u && y % 100u != 0u) || (y % 400u == 0u);
        }
    }

    hcpp::u32 Calendar::days_in(hcpp::u32 year, hcpp::u32 month) noexcept {
        static const hcpp::u8 dm[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        if (month == 2 && leap(year)) return 29;
        return (month >= 1 && month <= 12) ? dm[month - 1] : 30;
    }

    hcpp::u32 Calendar::first_weekday(hcpp::u32 year, hcpp::u32 month) noexcept {
        // Zeller congruence, monday=0 output
        if (month < 3) { month += 12; --year; }
        const hcpp::u32 k = year % 100;
        const hcpp::u32 j = year / 100;
        const hcpp::u32 h = (1 + 13 * (month + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
        return (h + 6) % 7;  // convert saturday=0 to monday=0
    }

    void Calendar::set_month(hcpp::u32 year, hcpp::u32 month) noexcept {
        if (month >= 1 && month <= 12) { year_ = year; month_ = month; }
    }

    void Calendar::set_selected(hcpp::u32 day) noexcept {
        if (day <= days_in(year_, month_)) selected_ = day;
    }

    hcpp::u32 Calendar::selected() const noexcept { return selected_; }
    hcpp::u32 Calendar::year() const noexcept { return year_; }
    hcpp::u32 Calendar::month() const noexcept { return month_; }

    void Calendar::prev_month() noexcept {
        if (month_ == 1) { month_ = 12; --year_; } else --month_;
    }

    void Calendar::next_month() noexcept {
        if (month_ == 12) { month_ = 1; ++year_; } else ++month_;
    }

    hcpp::u32 Calendar::day_at(hcpp::i32 x, hcpp::i32 y) const noexcept {
        const Rect r = bounds();
        const hcpp::i32 grid_y = r.y + 64;
        if (y < grid_y) return 0;
        const hcpp::i32 cell = r.w / 7;
        const hcpp::i32 col = (x - r.x) / cell;
        const hcpp::i32 row = (y - grid_y) / 32;
        if (col < 0 || col > 6 || row < 0 || row > 5) return 0;
        const hcpp::i32 idx = row * 7 + col - static_cast<hcpp::i32>(first_weekday(year_, month_));
        if (idx < 0 || idx >= static_cast<hcpp::i32>(days_in(year_, month_))) return 0;
        return static_cast<hcpp::u32>(idx + 1);
    }

    Size Calendar::measure(Size) noexcept { return Size{280, 260}; }

    void Calendar::paint(Canvas& canvas) noexcept {
        const Theme& theme = theme_active();
        const Rect r = bounds();
        if (!hype::font::hypefont_ready()) return;
        // month/year header + nav chevrons
        static const char* const mn[] = {"January","February","March","April",
            "May","June","July","August","September","October","November","December"};
        char hdr[24] = {};
        hcpp::u32 hp = 0;
        const char* m = mn[month_ - 1];
        for (hcpp::u32 i = 0; m[i] != '\0' && hp + 1 < sizeof(hdr); ++i) hdr[hp++] = m[i];
        hdr[hp++] = ' ';
        hdr[hp++] = static_cast<char>('0' + (year_ / 1000) % 10);
        hdr[hp++] = static_cast<char>('0' + (year_ / 100) % 10);
        hdr[hp++] = static_cast<char>('0' + (year_ / 10) % 10);
        hdr[hp++] = static_cast<char>('0' + year_ % 10);
        hdr[hp] = '\0';
        draw_text_sdf_styled(canvas, r.x + 8, r.y + 8,
                             hcpp::StringView{hdr, hp},
                             canvas.color(theme.fg), 14, 96, false);
        const hcpp::u32 nav = canvas.color(theme.muted_fg);
        canvas.draw_line(r.x + r.w - 44, r.y + 10, r.x + r.w - 50, r.y + 16, nav);
        canvas.draw_line(r.x + r.w - 50, r.y + 16, r.x + r.w - 44, r.y + 22, nav);
        canvas.draw_line(r.x + r.w - 20, r.y + 10, r.x + r.w - 14, r.y + 16, nav);
        canvas.draw_line(r.x + r.w - 14, r.y + 16, r.x + r.w - 20, r.y + 22, nav);
        // weekday header
        static const char* const wd[] = {"Mo","Tu","We","Th","Fr","Sa","Su"};
        const hcpp::i32 cell = r.w / 7;
        for (hcpp::u32 i = 0; i < 7; ++i) {
            draw_text_sdf_styled(canvas, r.x + i * cell + cell / 2 - 8, r.y + 36,
                                 hcpp::StringView{wd[i], 2},
                                 canvas.color(theme.muted_fg), 11, 96, false);
        }
        // day cells
        const hcpp::i32 grid_y = r.y + 64;
        const hcpp::u32 days = days_in(year_, month_);
        const hcpp::u32 first = first_weekday(year_, month_);
        for (hcpp::u32 d = 1; d <= days; ++d) {
            const hcpp::u32 idx = first + d - 1;
            const hcpp::i32 cx = r.x + static_cast<hcpp::i32>(idx % 7) * cell;
            const hcpp::i32 cy = grid_y + static_cast<hcpp::i32>(idx / 7) * 32;
            if (d == selected_) {
                canvas.fill_rounded_rect(Rect{cx + 2, cy + 2, cell - 4, 28}, 6,
                                         canvas.color(theme.accent));
            }
            char dd[3] = {};
            dd[0] = static_cast<char>('0' + d / 10);
            dd[1] = static_cast<char>('0' + d % 10);
            if (dd[0] == '0') { dd[0] = dd[1]; dd[1] = '\0'; } else dd[2] = '\0';
            hcpp::u32 dl = d < 10 ? 1u : 2u;
            draw_text_sdf_styled(canvas, cx + cell / 2 - static_cast<hcpp::i32>(dl) * 4,
                                 cy + 8, hcpp::StringView{dd, dl},
                                 canvas.color(d == selected_ ? theme.primary_fg
                                                             : theme.fg),
                                 12, 96, false);
        }
    }

    bool Calendar::handle_key(char ascii) noexcept {
        if (ascii == 'h') { prev_month(); return true; }
        if (ascii == 'l') { next_month(); return true; }
        return false;
    }

}  // namespace hype::ui
