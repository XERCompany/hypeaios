#include "kernel/boot/bootsplash.h"

#include "hcpp/fonts/font.hpp"
#include "hcpp/graphics/text.hpp"
#include "kernel/font/hypefont.h"
#include "kernel/font/hypetext.h"
#include "kernel/interrupts/idt.h"
#include "kernel/cfg/settings.h"
#include "kernel/serial.hpp"
#include "kernel/ui/canvas.h"
#include "kernel/ui/theme.h"

namespace hype::boot {

    namespace {

        constexpr hcpp::u32 wordmark_scale = 4;
        constexpr hcpp::u32 wordmark_ttf_px = 56;
        constexpr hcpp::u8 wordmark_ttf_weight = 96;
        constexpr hcpp::u32 label_ttf_px = 18;
        constexpr hcpp::u32 bar_height = 8;
        constexpr hcpp::u32 bar_max_width = 420;
        constexpr hcpp::u32 spinner_dots = 8;
        constexpr hcpp::u32 label_gap = 12;
        constexpr hcpp::i32 spinner_dx[spinner_dots] = {10, 7, 0, -7, -10, -7, 0, 7};
        constexpr hcpp::i32 spinner_dy[spinner_dots] = {0, 7, 10, 7, 0, -7, -10, -7};

        struct SplashState {
            hcpp::graphics::Framebuffer* fb = nullptr;
            hcpp::u32 bg_rgb = 0;
            hcpp::u32 accent_rgb = 0;
            hcpp::u32 fg = 0;
            hcpp::u32 accent = 0;
            hcpp::u32 muted = 0;
            hcpp::u32 muted_fg = 0;
            hcpp::u32 bar_x = 0;
            hcpp::u32 bar_y = 0;
            hcpp::u32 bar_w = 0;
            hcpp::u32 pct = 0;
            hcpp::u32 stage = 0;
            hcpp::u32 spin_fallback = 0;
            hcpp::i32 spin_cx = 0;
            hcpp::i32 spin_cy = 0;
            hcpp::u32 wordmark_x = 0;
            hcpp::u32 wordmark_y = 0;
            hcpp::u32 wordmark_w = 0;
            hcpp::u32 wordmark_h = 0;
            bool wordmark_ttf = false;
        };

        SplashState state{};

        // ---- async tips: game-style loading hints in the user language ---
        // Language comes from the OOBE persist key "oobe.lang" written at
        // first run; default English before first boot completes.
        struct TipSet {
            const char* lang;
            const char* const* tips;
            hcpp::u32 count;
        };

        static const char* const tips_en[] = {
            "Tip: talk is cheap, show me the code — Linus Torvalds",
            "Tip: premature optimization is the root of all evil — Knuth",
            "Tip: the best error message is the one never shown — Thomas Fuchs",
            "Tip: machines should think, people should dream — HypeAI",
            "Tip: first solve the problem, then write the code — John Johnson",
            "Tip: intelligence is the ability to adapt to change — Hawking",
            "Tip: every great system starts with a boot sector",
            "Tip: the computer was born to solve problems that did not exist before — Gates",
        };
        static const char* const tips_ru[] = {
            "Совет: болтун — находка для шпиона; код — для пользователя",
            "Совет: преждевременная оптимизация — корень всех зол — Кнут",
            "Совет: сначала решите задачу, затем пишите код — Джонсон",
            "Совет: машины должны думать, люди — мечтать — HypeAI",
            "Совет: интеллект — это способность адаптироваться к переменам — Хокинг",
            "Совет: лучшее сообщение об ошибке — то, которое не показано",
            "Совет: каждая великая система начинается с загрузочного сектора",
            "Совет: простота — залог надёжности — Эдсгер Дейкстра",
        };
        static const char* const tips_de[] = {
            "Tipp: erst das Problem lösen, dann den Code schreiben",
            "Tipp: verfrühte Optimierung ist die Wurzel allen Übels — Knuth",
            "Tipp: Maschinen sollen denken, Menschen sollen träumen — HypeAI",
            "Tipp: Intelligenz ist die Fähigkeit, sich an Veränderung anzupassen",
            "Tipp: jedes große System beginnt mit einem Bootsektor",
            "Tipp: die beste Fehlermeldung ist die, die nie erscheint",
        };
        static const char* const tips_fr[] = {
            "Astuce : résolvez d'abord le problème, puis écrivez le code",
            "Astuce : l'optimisation prématurée est la racine de tous les maux — Knuth",
            "Astuce : les machines doivent penser, les humains rêver — HypeAI",
            "Astuce : chaque grand système commence par un secteur de boot",
            "Astuce : le meilleur message d'erreur est celui qui ne s'affiche jamais",
        };
        static const char* const tips_es[] = {
            "Consejo: primero resuelve el problema, luego escribe el código",
            "Consejo: la optimización prematura es la raíz de todo mal — Knuth",
            "Consejo: las máquinas deben pensar, las personas soñar — HypeAI",
            "Consejo: todo gran sistema comienza con un sector de arranque",
            "Consejo: el mejor mensaje de error es el que nunca se muestra",
        };
        static const char* const tips_pt[] = {
            "Dica: primeiro resolva o problema, depois escreva o código",
            "Dica: otimização prematura é a raiz de todos os males — Knuth",
            "Dica: máquinas devem pensar, pessoas devem sonhar — HypeAI",
            "Dica: todo grande sistema começa com um setor de boot",
            "Dica: a melhor mensagem de erro é a que nunca aparece",
        };
        constexpr hcpp::u32 tips_en_count = 8;
        constexpr hcpp::u32 tips_ru_count = 8;
        constexpr hcpp::u32 tips_de_count = 6;
        constexpr hcpp::u32 tips_fr_count = 5;
        constexpr hcpp::u32 tips_es_count = 5;
        constexpr hcpp::u32 tips_pt_count = 5;

        struct TipState {
            const char* const* tips = tips_en;
            hcpp::u32 count = tips_en_count;
            hcpp::u32 index = 0;
            hcpp::u64 next_switch = 0;
            bool lang_loaded = false;
        };
        TipState tip{};

        bool str_eq(const char* a, const char* b) noexcept {
            if (a == nullptr || b == nullptr) return false;
            hcpp::size_t i = 0;
            while (a[i] != 0 && b[i] != 0) {
                if (a[i] != b[i]) return false;
                ++i;
            }
            return a[i] == b[i];
        }

        void tip_load_language() noexcept {
            if (tip.lang_loaded) return;
            tip.lang_loaded = true;
            const char* lang = cfg::settings_get("oobe.lang");
            if (lang == nullptr) return;
            if (str_eq(lang, "Русский")) { tip.tips = tips_ru; tip.count = tips_ru_count; }
            else if (str_eq(lang, "Deutsch")) { tip.tips = tips_de; tip.count = tips_de_count; }
            else if (str_eq(lang, "Français")) { tip.tips = tips_fr; tip.count = tips_fr_count; }
            else if (str_eq(lang, "Español")) { tip.tips = tips_es; tip.count = tips_es_count; }
            else if (str_eq(lang, "Português")) { tip.tips = tips_pt; tip.count = tips_pt_count; }
        }

        constexpr hcpp::u32 tip_rotate_ticks = 600;  // ~6 s at 100 Hz


        hcpp::u32 encode(hcpp::graphics::Framebuffer& fb, hcpp::u32 rgb) noexcept {
            return fb.encode_rgb(static_cast<hcpp::u8>(rgb >> 16),
                                 static_cast<hcpp::u8>(rgb >> 8),
                                 static_cast<hcpp::u8>(rgb));
        }

        hcpp::u32 encode_dim(hcpp::graphics::Framebuffer& fb, hcpp::u32 rgb, hcpp::u32 num,
                             hcpp::u32 den) noexcept {
            const hcpp::u32 r = ((rgb >> 16) & 0xFF) * num / den;
            const hcpp::u32 g = ((rgb >> 8) & 0xFF) * num / den;
            const hcpp::u32 b = (rgb & 0xFF) * num / den;
            return fb.encode_rgb(static_cast<hcpp::u8>(r), static_cast<hcpp::u8>(g),
                                 static_cast<hcpp::u8>(b));
        }

        hcpp::u32 bg_row_color(hcpp::u32 y) noexcept {
            const hcpp::u32 h = state.fb->height();
            const hcpp::u32 num = 60 + (h != 0 ? 40 * y / h : 0);
            return encode_dim(*state.fb, state.bg_rgb, num, 100);
        }

        void fill_bg_region(hcpp::u32 x, hcpp::u32 y, hcpp::u32 w, hcpp::u32 h) noexcept {
            for (hcpp::u32 row = 0; row < h; ++row) {
                state.fb->fill_rect(x, y + row, w, 1, bg_row_color(y + row));
            }
        }

        void paint_tip() noexcept {
            if (state.fb == nullptr || tip.tips == nullptr) return;
            tip_load_language();
            const hcpp::u32 tip_y = state.bar_y + bar_height + label_gap + 34;
            hcpp::u32 clear_h = 22;
            if (font::hypefont_ready()) {
                const hcpp::i32 line = font::text_line_height(label_ttf_px - 2);
                if (line > 0) clear_h = static_cast<hcpp::u32>(line) + 4;
            }
            fill_bg_region(24, tip_y, state.fb->width() - 48, clear_h);
            const char* text = tip.tips[tip.index % tip.count];
            // center-ish: cap width; draw dimmer than stage label
            boot_draw_text(*state.fb, 24, tip_y, text,
                           encode_dim(*state.fb, state.accent_rgb, 2, 3), 1);
        }

        void paint_bar() noexcept {
            state.fb->fill_rect(state.bar_x, state.bar_y, state.bar_w, bar_height, state.muted);
            const hcpp::u32 fill = state.bar_w * state.pct / 100;
            if (fill != 0) {
                state.fb->fill_rect(state.bar_x, state.bar_y, fill, bar_height, state.accent);
            }
        }

        void paint_label(hcpp::StringView name) noexcept {
            const hcpp::u32 label_y = state.bar_y + bar_height + label_gap;
            // The clear band must cover the real rasterized line height:
            // hypetext applies the UI DPI scale to the logical size, so a
            // fixed-height erase leaves rows of the previous stage label
            // in place and successive labels pile up into unreadable mush.
            hcpp::u32 clear_h = 22;
            if (font::hypefont_ready()) {
                const hcpp::i32 line = font::text_line_height(label_ttf_px);
                if (line > 0 && static_cast<hcpp::u32>(line) + 4 > clear_h) {
                    clear_h = static_cast<hcpp::u32>(line) + 4;
                }
            }
            fill_bg_region(state.bar_x, label_y, state.bar_w, clear_h);
            boot_draw_text(*state.fb, state.bar_x, label_y, name,
                           state.muted_fg, 1);
        }

        void paint_wordmark() noexcept {
            hcpp::graphics::Framebuffer& fb = *state.fb;
            if (font::hypefont_ready()) {
                const hcpp::i32 text_w =
                    font::text_measure("HYPEAI OS", wordmark_ttf_px);
                const hcpp::i32 text_h = static_cast<hcpp::i32>(
                    font::text_line_height(wordmark_ttf_px));
                state.wordmark_w =
                    text_w > 0 ? static_cast<hcpp::u32>(text_w) : 0;
                state.wordmark_h = text_h > 0 ? static_cast<hcpp::u32>(text_h)
                                              : wordmark_ttf_px;
                state.wordmark_x = fb.width() > state.wordmark_w
                                       ? (fb.width() - state.wordmark_w) / 2
                                       : 0;
                state.wordmark_y =
                    fb.height() > state.wordmark_h
                        ? fb.height() * 2 / 5 - state.wordmark_h / 2
                        : 0;
                font::text_draw_styled(fb, static_cast<hcpp::i32>(state.wordmark_x),
                                       static_cast<hcpp::i32>(state.wordmark_y),
                                       "HYPEAI OS", state.fg, wordmark_ttf_px,
                                       wordmark_ttf_weight, false);
                state.wordmark_ttf = true;
                serial::write_line("boot font=ttf");
                return;
            }
            const hcpp::fonts::FontFace* face = hcpp::fonts::default_font();
            state.wordmark_w =
                face != nullptr
                    ? static_cast<hcpp::u32>(
                          ui::text_extent("HYPEAI OS", *face).width) *
                          wordmark_scale
                    : 0;
            state.wordmark_h =
                (face != nullptr ? face->height : 16) * wordmark_scale;
            state.wordmark_x = fb.width() > state.wordmark_w
                                   ? (fb.width() - state.wordmark_w) / 2
                                   : 0;
            state.wordmark_y = fb.height() > state.wordmark_h
                                   ? fb.height() * 2 / 5 - state.wordmark_h / 2
                                   : 0;
            boot_draw_text(fb, state.wordmark_x, state.wordmark_y, "HYPEAI OS",
                           state.fg, wordmark_scale);
        }

    }  // namespace

    void boot_draw_text(hcpp::graphics::Framebuffer& fb, hcpp::u32 x, hcpp::u32 y,
                        hcpp::StringView text, hcpp::u32 color, hcpp::u32 scale) noexcept {
        if (font::hypefont_ready()) {
            font::text_draw(fb, static_cast<hcpp::i32>(x),
                            static_cast<hcpp::i32>(y), text, color,
                            scale * label_ttf_px);
            return;
        }
        hcpp::graphics::draw_text(fb, x, y, text, color, scale);
    }

    void boot_splash_begin(hcpp::graphics::Framebuffer& fb) noexcept {
        if (!fb.valid()) {
            state.fb = nullptr;
            return;
        }
        const ui::Theme& theme = ui::theme_dark();
        state.fb = &fb;
        state.bg_rgb = theme.bg;
        state.accent_rgb = theme.accent;
        state.fg = encode(fb, theme.fg);
        state.accent = encode(fb, theme.accent);
        state.muted = encode(fb, theme.muted);
        state.muted_fg = encode(fb, theme.muted_fg);
        state.pct = 0;
        state.stage = 0;
        state.spin_fallback = 0;

        for (hcpp::u32 y = 0; y < fb.height(); ++y) {
            fb.fill_rect(0, y, fb.width(), 1, bg_row_color(y));
        }

        state.wordmark_ttf = false;
        if (!font::hypefont_ready()) {
            font::font_init();
        }
        paint_wordmark();

        state.bar_w = fb.width() - 80 < bar_max_width ? fb.width() - 80 : bar_max_width;
        state.bar_x = (fb.width() - state.bar_w) / 2;
        state.bar_y = fb.height() * 2 / 3;
        state.spin_cx = static_cast<hcpp::i32>(state.bar_x + state.bar_w + 24);
        state.spin_cy = static_cast<hcpp::i32>(state.bar_y + bar_height / 2);

        paint_bar();
        tip.next_switch = interrupts::pit_ticks() + tip_rotate_ticks;
        paint_tip();
        boot_splash_spinner();
        serial::write_line("boot splash=shown");
    }

    void boot_splash_hold() noexcept {
        if (state.fb == nullptr) {
            return;
        }
        if (interrupts::interrupts_initialized()) {
            interrupts::pit_wait_ticks(8);
            return;
        }
        for (volatile hcpp::u32 spin = 0; spin < 40000000; ++spin) {
        }
    }

    void boot_splash_stage(hcpp::StringView name, hcpp::u32 pct) noexcept {
        if (state.fb == nullptr) {
            return;
        }
        state.pct = pct > 100 ? 100 : pct;
        ++state.stage;
        paint_bar();
        paint_label(name);
        if (!state.wordmark_ttf && state.wordmark_w != 0 &&
            font::hypefont_ready()) {
            fill_bg_region(state.wordmark_x, state.wordmark_y, state.wordmark_w,
                           state.wordmark_h);
            paint_wordmark();
        }
        boot_splash_spinner();
        serial::write("boot splash stage=");
        serial::write_dec32(state.stage);
        serial::write("\r\n");
    }

    // AsyncLoadSplashStage pump: non-blocking animation tick — rotates
    // the spinner frame and swaps the tip every few seconds. Safe to
    // call from any boot-context wait loop; paints only when something
    // actually changed (TCG capture rule).
    void boot_splash_pump() noexcept {
        if (state.fb == nullptr) return;
        const hcpp::u64 ticks = interrupts::pit_ticks();
        if (ticks == 0) return;
        if (tip.next_switch == 0) {
            tip.next_switch = ticks + tip_rotate_ticks;
        }
        if (ticks >= tip.next_switch) {
            tip.index = (tip.index + 1) % (tip.count != 0 ? tip.count : 1);
            tip.next_switch = ticks + tip_rotate_ticks;
            paint_tip();
        }
        // repaint only when the spinner frame actually advanced — under
        // TCG a continuous repaint means captures catch mid-paint frames
        static hcpp::u32 last_frame = 0xFFFFFFFF;
        const hcpp::u32 frame = static_cast<hcpp::u32>((ticks / 4) % spinner_dots);
        if (frame != last_frame) {
            last_frame = frame;
            boot_splash_spinner();
        }
    }

    void boot_splash_spinner() noexcept {
        if (state.fb == nullptr) {
            return;
        }
        fill_bg_region(static_cast<hcpp::u32>(state.spin_cx - 14),
                       static_cast<hcpp::u32>(state.spin_cy - 14), 28, 28);
        const hcpp::u64 ticks = interrupts::pit_ticks();
        const hcpp::u32 frame =
            ticks != 0 ? static_cast<hcpp::u32>((ticks / 4) % spinner_dots)
                       : (state.spin_fallback++ % spinner_dots);
        for (hcpp::u32 i = 0; i < spinner_dots; ++i) {
            const hcpp::u32 trail = (i + spinner_dots - frame) % spinner_dots;
            const hcpp::u32 color =
                trail == 0 ? state.accent
                           : trail < 4 ? encode_dim(*state.fb, state.accent_rgb, 8 - trail * 2, 8)
                                       : state.muted;
            state.fb->fill_rect(static_cast<hcpp::u32>(state.spin_cx + spinner_dx[i] - 2),
                                static_cast<hcpp::u32>(state.spin_cy + spinner_dy[i] - 2), 4, 4,
                                color);
        }
    }

    void boot_splash_end() noexcept {
        if (state.fb == nullptr) {
            return;
        }
        for (hcpp::u32 pass = 0; pass < 2; ++pass) {
            for (hcpp::u32 y = 0; y < state.fb->height(); y += 2) {
                for (hcpp::u32 x = 0; x < state.fb->width(); x += 2) {
                    hcpp::u8 r = 0;
                    hcpp::u8 g = 0;
                    hcpp::u8 b = 0;
                    state.fb->decode_rgb(state.fb->get_pixel(x, y), r, g, b);
                    state.fb->fill_rect(x, y, 2, 2,
                                        state.fb->encode_rgb(static_cast<hcpp::u8>(r / 2),
                                                             static_cast<hcpp::u8>(g / 2),
                                                             static_cast<hcpp::u8>(b / 2)));
                }
            }
            interrupts::pit_wait_ticks(2);
        }
        for (hcpp::u32 y = 0; y < state.fb->height(); ++y) {
            state.fb->fill_rect(0, y, state.fb->width(), 1, bg_row_color(y));
        }
        state.fb = nullptr;
        if (!state.wordmark_ttf) {
            serial::write_line("boot font=bitmap");
        }
        serial::write_line("boot splash=done");
    }

}
