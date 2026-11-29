#include "kernel/oobe/oobe.h"
#include "kernel/hello/hello.h"
#include "kernel/wifi/wifi.h"
#include "kernel/vpn/wireguard.h"
#include "kernel/vpn/shadowsocks.h"

#include "kernel/cfg/settings.h"
#include "kernel/font/hypetext.h"
#include "kernel/input/scancode.h"
#include "kernel/serial.hpp"
#include "kernel/time/rtc.h"
#include "kernel/ui/canvas.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/huitokens.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"

// OOBE wizard (user directive 2026-11-29): first-run setup in cyberpunk
// style — 7 steps over a procedural neon-grid background, shadcn-style
// card layout (step rail semantics rendered as progress segments).
// All answers persist into the settings store; "oobe.done" gates re-run.

namespace hype::oobe {

    namespace {

        constexpr hcpp::u32 step_count = 7;
        const char* const step_titles[step_count] = {
            "Choose your language",
            "Choose your time zone",
            "Audio output",
            "Network connection",
            "Create your account",
            "VPN connection",
            "Device identity",
        };
        const char* const step_keys[step_count] = {
            "oobe.lang", "oobe.tz", "oobe.audio", "oobe.net",
            "oobe.user", "oobe.vpn", "oobe.identity",
        };

        const char* const languages[] = {
            "English", "Русский", "Deutsch", "Français", "Español",
            "Português", "", "",
        };
        constexpr hcpp::u32 lang_count = 8;

        const char* const timezones[] = {
            "UTC-12 Baker Island", "UTC-11 Samoa", "UTC-10 Hawaii",
            "UTC-9 Alaska", "UTC-8 Los Angeles", "UTC-7 Denver",
            "UTC-6 Chicago", "UTC-5 New York", "UTC-4 Santiago",
            "UTC-3 São Paulo", "UTC-2 South Georgia", "UTC-1 Azores",
            "UTC+0 London", "UTC+1 Berlin", "UTC+2 Kyiv", "UTC+3 Moscow",
            "UTC+4 Dubai", "UTC+5 Karachi", "UTC+5:30 Mumbai",
            "UTC+6 Dhaka", "UTC+7 Bangkok", "UTC+8 Beijing",
            "UTC+9 Tokyo", "UTC+10 Sydney", "UTC+11 Solomon",
            "UTC+12 Auckland",
        };
        constexpr hcpp::u32 tz_count = 26;

        const char* const audio_outputs[] = {
            "HDA — Realtek HD Audio (default)",
            "Bluetooth Audio Output",
            "USB Audio",
        };
        constexpr hcpp::u32 audio_count = 3;

        const char* const net_options[] = {
            "Ethernet — wired (detected)",
            "Wi-Fi — wireless",
            "Offline — skip networking",
        };
        constexpr hcpp::u32 net_count = 3;

        const char* const cred_methods[] = {
            "PinCode — numeric PIN",
            "Password — full password",
            "Passkey Flash — USB token",
        };
        constexpr hcpp::u32 cred_count = 3;

        const char* const vpn_options[] = {
            "Skip — no VPN",
            "WireGuard — paste config",
            "Shadowsocks — paste ss:// link",
            "OpenVPN — paste config",
        };
        constexpr hcpp::u32 vpn_count = 4;

        Step step = Step::Language;
        hcpp::u32 sel = 0;            // selection index within list steps
        bool active = false;
        bool dirty = true;
        hcpp::u32 anim_tick = 0;

        // text input state (steps 5-7)
        constexpr hcpp::size_t field_cap = 96;
        char fields[8][field_cap];
        hcpp::u32 field_len[8];
        hcpp::u32 focus_field = 0;
        hcpp::u32 step_field_count = 0;

        void field_reset(hcpp::u32 count) noexcept {
            step_field_count = count;
            focus_field = 0;
            for (hcpp::u32 i = 0; i < 8; ++i) {
                fields[i][0] = '\0';
                field_len[i] = 0;
            }
        }

        void field_type(char ascii) noexcept {
            if (focus_field >= step_field_count) return;
            char* f = fields[focus_field];
            hcpp::u32& len = field_len[focus_field];
            if (ascii == '\b') {
                if (len != 0) f[--len] = '\0';
                return;
            }
            if (ascii >= 32 && ascii < 127 && len + 1 < field_cap - 1) {
                f[len++] = ascii;
                f[len] = '\0';
            }
        }

        // ---- cyberpunk procedural background ---------------------------
        // Deep black + perspective neon grid scrolling toward the horizon
        // + cyan glow band at the horizon line. Cheap: lines only.
        void paint_background(ui::Canvas& canvas, const ui::Rect& screen) noexcept {
            const ui::Theme& theme = ui::theme_active();
            canvas.fill_rect(screen, canvas.color(theme.bg));
            const hcpp::i32 horizon = screen.h * 2 / 5;
            // horizon glow: a few alpha-blended cyan scanlines
            const hcpp::u32 glow = canvas.color(theme.accent);
            for (hcpp::i32 i = 0; i < 4; ++i) {
                canvas.fill_rect_alpha(
                    ui::Rect{0, horizon - 6 + i * 3, screen.w, 2}, glow,
                    static_cast<hcpp::u8>(26 - i * 5));
            }
            // perspective horizontal grid lines below horizon, spacing
            // grows quadratically; scroll by anim_tick for motion.
            const hcpp::u32 grid = canvas.color(theme.border_strong);
            hcpp::i32 y = horizon + ((anim_tick / 2) % 24);
            hcpp::i32 gap = 10;
            while (y < screen.h) {
                canvas.fill_rect_alpha(ui::Rect{0, y, screen.w, 1}, grid, 30);
                y += gap;
                gap += gap / 2 + 2;
            }
            // vertical vanishing lines fanning from screen center
            const hcpp::i32 cx = screen.w / 2;
            for (hcpp::i32 i = -10; i <= 10; ++i) {
                const hcpp::i32 x_top = cx + i * 20;
                const hcpp::i32 x_bot = cx + i * (screen.w / 8);
                canvas.draw_line(x_top, horizon, x_bot, screen.h, grid);
            }
            // CRT scanlines: sparse alpha darkening rows across the whole
            // frame — the cyberpunk retro-terminal texture. Cheap: one
            // row every 4px at very low alpha.
            const hcpp::u32 dark = canvas.color(0x000000);
            for (hcpp::i32 sy = 0; sy < screen.h; sy += 4) {
                canvas.fill_rect_alpha(ui::Rect{0, sy, screen.w, 1}, dark, 34);
            }
            // Vignette: darken the four edges inward with alpha bands so
            // the eye falls to the centered card.
            for (hcpp::i32 band = 0; band < 5; ++band) {
                const hcpp::u8 a = static_cast<hcpp::u8>(40 - band * 7);
                const hcpp::i32 t = band * 14;
                canvas.fill_rect_alpha(ui::Rect{0, t, screen.w, 12}, dark, a);
                canvas.fill_rect_alpha(
                    ui::Rect{0, screen.h - t - 12, screen.w, 12}, dark, a);
                canvas.fill_rect_alpha(ui::Rect{t, 0, 12, screen.h}, dark, a);
                canvas.fill_rect_alpha(
                    ui::Rect{screen.w - t - 12, 0, 12, screen.h}, dark, a);
            }
        }

        // ---- generic drawing helpers -----------------------------------
        void draw_text(ui::Canvas& canvas, hcpp::i32 x, hcpp::i32 y,
                       hcpp::StringView text, hcpp::u32 rgb,
                       hcpp::u32 px) noexcept {
            if (!hype::font::hypefont_ready()) return;
            draw_text_sdf_styled(canvas, x, y, text, rgb, px, 96, false);
        }

        hcpp::i32 measure(hcpp::StringView text, hcpp::u32 px) noexcept {
            return hype::font::hypefont_ready()
                       ? hype::font::text_measure(text, px) : 0;
        }

        // option row: radio-style selectable line, cyberpunk — neon
        // left-notch on the selected row, hairline rows otherwise.
        bool option_row(ui::Canvas& canvas, ui::Rect row,
                        hcpp::StringView label, bool selected,
                        const ui::Theme& theme) noexcept {
            if (selected) {
                canvas.fill_rounded_rect(row, 3, canvas.color(theme.secondary));
                canvas.fill_rect(ui::Rect{row.x, row.y, 3, row.h},
                                 canvas.color(theme.accent));
            }
            draw_text(canvas, row.x + 16, row.y + (row.h - 16) / 2, label,
                      canvas.color(selected ? theme.fg : theme.muted_fg), 14);
            return selected;
        }

        // text field: hairline box + content + caret when focused
        void field_row(ui::Canvas& canvas, ui::Rect row, hcpp::u32 index,
                       hcpp::StringView placeholder, bool masked,
                       const ui::Theme& theme) noexcept {
            const bool focused = index == focus_field && step_field_count != 0;
            canvas.fill_rounded_rect(row, 3, canvas.color(theme.surface_sunk));
            canvas.stroke_rounded_rect(
                row, 3,
                canvas.color(focused ? theme.accent : theme.border));
            char shown[field_cap + 8];
            hcpp::u32 n = 0;
            const char* src = fields[index];
            const hcpp::u32 len = field_len[index];
            if (masked) {
                for (hcpp::u32 i = 0; i < len && n + 1 < sizeof(shown); ++i)
                    shown[n++] = '\xE2';  // bullet approximated below
                shown[n] = '\0';
                // bullets: use asterisks for safety with glyphs
                n = 0;
                for (hcpp::u32 i = 0; i < len && n + 1 < sizeof(shown); ++i)
                    shown[n++] = '*';
                shown[n] = '\0';
            } else {
                for (hcpp::u32 i = 0; i < len && n + 1 < sizeof(shown); ++i)
                    shown[n++] = src[i];
                shown[n] = '\0';
            }
            if (n == 0 && !placeholder.empty()) {
                draw_text(canvas, row.x + 10, row.y + (row.h - 15) / 2,
                          placeholder, canvas.color(theme.muted_fg), 13);
            } else {
                draw_text(canvas, row.x + 10, row.y + (row.h - 15) / 2,
                          hcpp::StringView{shown, n},
                          canvas.color(theme.fg), 13);
                if (focused) {
                    const hcpp::i32 cx = row.x + 10 +
                        measure(hcpp::StringView{shown, n}, 13) + 2;
                    canvas.fill_rect(ui::Rect{cx, row.y + 5, 2, row.h - 10},
                                     canvas.color(theme.accent));
                }
            }
        }

        void button_row(ui::Canvas& canvas, ui::Rect r, hcpp::StringView label,
                        bool primary, const ui::Theme& theme) noexcept {
            if (primary) {
                canvas.fill_rounded_rect(r, 3, canvas.color(theme.accent));
            } else {
                canvas.stroke_rounded_rect(r, 3, canvas.color(theme.border_strong));
            }
            const hcpp::i32 tw = measure(label, 13);
            draw_text(canvas, r.x + (r.w - tw) / 2, r.y + (r.h - 15) / 2, label,
                      canvas.color(primary ? theme.accent_fg : theme.fg), 13);
        }

        void persist_step() noexcept {
            char val[160];
            hcpp::u32 n = 0;
            auto append = [&](const char* s) {
                for (hcpp::u32 i = 0; s[i] != '\0' && n + 1 < sizeof(val); ++i)
                    val[n++] = s[i];
                val[n] = '\0';
            };
            val[0] = '\0';
            switch (step) {
                case Step::Language: append(languages[sel]); break;
                case Step::Timezone: append(timezones[sel]); break;
                case Step::Audio: append(audio_outputs[sel]); break;
                case Step::Network: append(net_options[sel]); break;
                case Step::User: {
                    append(fields[0]);
                    append("|");
                    append(cred_methods[sel]);
                    break;
                }
                case Step::Vpn: {
                    append(vpn_options[sel]);
                    if (field_len[0] != 0) {
                        append("|");
                        append(fields[0]);
                    }
                    // WireGuard selected with a config paste: parse and
                    // bring the tunnel up right away — the pump in the
                    // main loop drives retransmits until established.
                    if (sel == 1 && field_len[0] != 0) {
                        fields[0][field_len[0]] = '\0';
                        // the wizard field is single-line: semicolons
                        // stand in for the config's line breaks
                        for (hcpp::u32 ci = 0; ci < field_len[0]; ++ci)
                            if (fields[0][ci] == ';') fields[0][ci] = '\n';
                        if (vpn::wg_configure(fields[0])) {
                            vpn::wg_up();
                        }
                    } else if (sel == 2 && field_len[0] != 0) {
                        fields[0][field_len[0]] = '\0';
                        static hype::vpn::SsTunnel ss_tunnel;
                        static char ss_host[128];
                        hcpp::u16 ss_port = 0;
                        if (hype::vpn::ss_configure(ss_tunnel, fields[0],
                                                    ss_host, sizeof(ss_host),
                                                    &ss_port)) {
                            serial::write("oobe ss=configured\r\n");
                        }
                    }
                    break;
                }
                case Step::Identity: {
                    append(fields[0]); append("|");
                    append(fields[1]); append("|");
                    append(fields[2]);
                    // dedicated keys for the network identity
                    cfg::settings_set("net.hostname", fields[0]);
                    cfg::settings_set("net.domain", fields[1]);
                    cfg::settings_set("geo.location", fields[2]);
                    break;
                }
                default: break;
            }
            cfg::settings_set(step_keys[static_cast<hcpp::u32>(step)], val);
            serial::write("oobe step=");
            serial::write_dec32(static_cast<hcpp::u32>(step));
            serial::write(" saved\r\n");
        }

        void enter_step() noexcept {
            sel = 0;
            dirty = true;
            switch (step) {
                case Step::User: field_reset(2); break;      // username, secret
                case Step::Vpn: field_reset(1); break;       // config paste
                case Step::Identity: field_reset(3); break;  // host/domain/geo
                default: field_reset(0); break;
            }
            // language step defaults to English index 0; tz to Moscow UTC+3
            if (step == Step::Timezone) sel = 15;
        }

        void enroll_user_step() noexcept {
            // Step::User wires to the real hello subsystem: register the
            // account, enroll the chosen credential (PIN/password/passkey
            // flash) with the typed secret.
            if (field_len[0] == 0) return;
            hcpp::StringView name(fields[0], field_len[0]);
            hcpp::u32 uid = hello::hello_find_user(name);
            if (uid == 0) uid = hello::hello_register_user(name);
            if (uid == 0) return;
            hello::HelloMethod method = hello::HelloMethod::PinCode;
            if (sel == 1) method = hello::HelloMethod::Password;
            else if (sel == 2) method = hello::HelloMethod::PasskeyFlash;
            if (field_len[1] != 0) {
                hello::hello_enroll(uid, method, fields[1], field_len[1]);
            }
            serial::write("oobe enroll uid=");
            serial::write_dec32(uid);
            serial::write("\r\n");
        }

        void advance() noexcept {
            if (step == Step::User) enroll_user_step();
            persist_step();
            if (step == Step::Identity) {
                step = Step::Done;
                cfg::settings_set("oobe.done", "1");
                serial::write_line("oobe done=1");
                active = false;
                return;
            }
            step = static_cast<Step>(static_cast<hcpp::u8>(step) + 1);
            enter_step();
        }

        hcpp::u32 list_count_for_step() noexcept {
            switch (step) {
                case Step::Language: return lang_count;
                case Step::Timezone: return tz_count;
                case Step::Audio: return audio_count;
                case Step::Network: return net_count;
                case Step::User: return cred_count;
                case Step::Vpn: return vpn_count;
                default: return 0;
            }
        }

        const char* const* list_for_step() noexcept {
            switch (step) {
                case Step::Language: return languages;
                case Step::Timezone: return timezones;
                case Step::Audio: return audio_outputs;
                case Step::Network: return net_options;
                case Step::User: return cred_methods;
                case Step::Vpn: return vpn_options;
                default: return nullptr;
            }
        }

        void paint(hcpp::graphics::Framebuffer& fb) noexcept {
            ui::Canvas canvas(fb);
            const ui::Theme& theme = ui::theme_active();
            const ui::Rect screen{0, 0, static_cast<hcpp::i32>(fb.width()),
                                  static_cast<hcpp::i32>(fb.height())};
            paint_background(canvas, screen);
            // Card: centered, shadcn-like proportions, cyberpunk edges
            const hcpp::i32 cw = 560;
            const hcpp::i32 ch = 520;
            const ui::Rect card{(screen.w - cw) / 2, (screen.h - ch) / 2, cw, ch};
            ui::hui::draw_shadow(canvas, card, 6, ui::hui::HuiShadowLevel::Lg);
            canvas.fill_rounded_rect(card, 6, canvas.color(theme.card));
            canvas.stroke_rounded_rect(card, 6, canvas.color(theme.border_strong));
            // neon top hairline
            canvas.fill_rect(ui::Rect{card.x + 2, card.y + 1, card.w - 4, 2},
                             canvas.color(theme.accent));

            hcpp::i32 y = card.y + 28;
            // step caption
            char caption[40];
            hcpp::u32 cn = 0;
            const char* pre = "Setup — step ";
            for (hcpp::u32 i = 0; pre[i] != '\0'; ++i) caption[cn++] = pre[i];
            caption[cn++] = static_cast<char>('1' + static_cast<hcpp::u8>(step));
            caption[cn++] = ' ';
            caption[cn++] = 'o';
            caption[cn++] = 'f';
            caption[cn++] = ' ';
            caption[cn++] = '7';
            caption[cn] = '\0';
            draw_text(canvas, card.x + 32, y, hcpp::StringView{caption, cn},
                      canvas.color(theme.muted_fg), 12);
            y += 26;

            // progress segments
            const hcpp::i32 seg_w = (card.w - 64 - 6 * 6) / 7;
            for (hcpp::u32 i = 0; i < 7; ++i) {
                const ui::Rect seg{card.x + 32 + static_cast<hcpp::i32>(i) * (seg_w + 6),
                                   y, seg_w, 4};
                canvas.fill_rounded_rect(
                    seg, 2,
                    canvas.color(i <= static_cast<hcpp::u32>(step)
                                     ? theme.accent : theme.border));
            }
            y += 22;

            // title
            hcpp::StringView title{step_titles[static_cast<hcpp::u32>(step)]};
            // measure length
            draw_text(canvas, card.x + 32, y, title, canvas.color(theme.fg), 22);
            y += 44;

            // content
            const char* const* items = list_for_step();
            const hcpp::u32 count = list_count_for_step();
            hcpp::i32 content_y = y;
            const hcpp::i32 row_h = 34;
            // list steps render at most 8 visible rows (tz scrolls by sel)
            hcpp::u32 first = 0;
            if (count > 8) {
                first = sel > 4 ? sel - 4 : 0;
                if (first + 8 > count) first = count - 8;
            }
            const hcpp::u32 visible = count > 8 ? 8 : count;
            if (items != nullptr) {
                for (hcpp::u32 i = 0; i < visible; ++i) {
                    const hcpp::u32 idx = first + i;
                    const ui::Rect row{card.x + 32, content_y, card.w - 64, row_h - 4};
                    hcpp::StringView label{items[idx]};
                    option_row(canvas, row, label, idx == sel, theme);
                    content_y += row_h;
                }
                content_y += 8;
            }

            // network step live status: wifi subsystem state + scan
            // results count, painted under the radio rows so the user
            // sees the wireless hardware come up in real time.
            if (step == Step::Network) {
                char status[80];
                hcpp::u32 sp = 0;
                const char* p1 = "wifi: ";
                for (hcpp::u32 i = 0; p1[i] != '\0'; ++i) status[sp++] = p1[i];
                const char* st = wifi::wifi_state_name();
                for (hcpp::u32 i = 0; st[i] != '\0' && sp + 1 < sizeof(status); ++i)
                    status[sp++] = st[i];
                const char* p2 = "  networks: ";
                for (hcpp::u32 i = 0; p2[i] != '\0'; ++i) status[sp++] = p2[i];
                const hcpp::u32 nn = wifi::wifi_network_count();
                if (nn >= 10) status[sp++] = static_cast<char>('0' + nn / 10);
                status[sp++] = static_cast<char>('0' + nn % 10);
                status[sp] = '\0';
                draw_text(canvas, card.x + 32, content_y + 2,
                          hcpp::StringView{status},
                          canvas.color(theme.muted_fg), 12);
                content_y += 22;
            }

            // fields
            if (step_field_count != 0) {
                const char* placeholders[3] = {nullptr, nullptr, nullptr};
                bool masked[3] = {false, false, false};
                if (step == Step::User) {
                    placeholders[0] = "username";
                    placeholders[1] = "pin / password / token secret";
                    masked[1] = true;
                } else if (step == Step::Vpn) {
                    placeholders[0] = "wg config, ; as line breaks (optional)";
                } else if (step == Step::Identity) {
                    placeholders[0] = "computer name";
                    placeholders[1] = "domain (optional)";
                    placeholders[2] = "location / geo (optional)";
                }
                for (hcpp::u32 i = 0; i < step_field_count; ++i) {
                    const ui::Rect row{card.x + 32, content_y, card.w - 64, 34};
                    field_row(canvas, row, i,
                              placeholders[i] != nullptr
                                  ? hcpp::StringView{placeholders[i]}
                                  : hcpp::StringView{},
                              masked[i], theme);
                    content_y += 44;
                }
            }

            // footer buttons
            const ui::Rect next_btn{card.x + card.w - 32 - 120,
                                    card.y + card.h - 56, 120, 36};
            const bool last = step == Step::Identity;
            button_row(canvas, next_btn,
                       last ? hcpp::StringView{"Finish"}
                            : hcpp::StringView{"Next"},
                       true, theme);
            const ui::Rect back_btn{card.x + 32, card.y + card.h - 56, 100, 36};
            button_row(canvas, back_btn, hcpp::StringView{"Back"}, false, theme);

            // clock bottom-right, cyberpunk accent
            hype::time::RtcTime now{};
            if (hype::time::rtc_now(now) && hype::font::hypefont_ready()) {
                char clk[6];
                clk[0] = static_cast<char>('0' + (now.hour / 10) % 10);
                clk[1] = static_cast<char>('0' + now.hour % 10);
                clk[2] = ':';
                clk[3] = static_cast<char>('0' + (now.minute / 10) % 10);
                clk[4] = static_cast<char>('0' + now.minute % 10);
                clk[5] = '\0';
                draw_text(canvas, screen.w - 110, screen.h - 46,
                          hcpp::StringView{clk, 5},
                          canvas.color(theme.accent), 20);
            }
        }

    }  // namespace

    bool oobe_needed() noexcept {
        return !cfg::settings_get_bool("oobe.done");
    }

    void oobe_begin(hcpp::graphics::Framebuffer&) noexcept {
        step = Step::Language;
        active = true;
        enter_step();
        serial::write_line("oobe begin=language");
    }

    bool oobe_active() noexcept { return active; }

    void oobe_frame(hcpp::graphics::Framebuffer& fb) noexcept {
        if (!active) return;
        ++anim_tick;
        // Static frame: repaint ONLY on interaction. Under TCG a single
        // full-screen paint costs ~a second — any periodic repaint makes
        // the scanout permanently mid-frame, so the animated grid scroll
        // is traded for a steady picture (the grid itself stays as the
        // cyberpunk backdrop, just not scrolling).
        if (dirty) {
            paint(fb);
            dirty = false;
        }
    }

    bool oobe_handle_char(char ascii) noexcept {
        if (!active) return false;
        // keyring sentinel bytes for arrows (see keyring.cc)
        const hcpp::u32 count0 = list_count_for_step();
        if ((ascii == 1 || ascii == 2) && count0 != 0) {
            sel = ascii == 1 ? (sel == 0 ? count0 - 1 : sel - 1)
                             : (sel + 1) % count0;
            dirty = true;
            return true;
        }
        if (ascii == 1 || ascii == 2 || ascii == 3 || ascii == 4) {
            return true;  // swallowed: arrows mean nothing in field steps
        }
        if (step_field_count != 0 && focus_field < step_field_count) {
            if (ascii == '\t') {
                focus_field = (focus_field + 1) % step_field_count;
            } else if (ascii == '\n' || ascii == '\r') {
                if (focus_field + 1 < step_field_count) {
                    ++focus_field;
                } else {
                    advance();
                }
            } else {
                field_type(ascii);
            }
            dirty = true;
            return true;
        }
        if (ascii == '\n' || ascii == '\r') {
            advance();
            return true;
        }
        if (ascii == '\t' && step_field_count != 0) {
            focus_field = (focus_field + 1) % step_field_count;
            dirty = true;
            return true;
        }
        return false;
    }

    bool oobe_handle_key(hcpp::u16 code) noexcept {
        if (!active) return false;
        const hcpp::u32 count = list_count_for_step();
        if (code == 72 && count != 0) {            // up
            sel = sel == 0 ? count - 1 : sel - 1;
            dirty = true;
            return true;
        }
        if (code == 80 && count != 0) {            // down
            sel = (sel + 1) % count;
            dirty = true;
            return true;
        }
        if (code == 28) {                          // enter
            advance();
            return true;
        }
        return false;
    }

    bool oobe_handle_click(hcpp::i32, hcpp::i32) noexcept {
        // mouse rows hit-testing lands with the desktop pointer pass;
        // keyboard-first for now (OOBE machines often lack mouse setup).
        return active;
    }

}  // namespace hype::oobe
