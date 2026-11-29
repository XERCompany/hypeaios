#include "kernel/oobe/oobe.h"
#include "kernel/bt/bt.h"
#include "kernel/cfg/settings.h"
#include "kernel/db/sql.h"
#include "kernel/font/hypetext.h"
#include "kernel/hello/hello.h"
#include "kernel/input/hypeptr.h"
#include "kernel/input/scancode.h"
#include "kernel/lang/i18n.h"
#include "kernel/lang/i18nchange.h"
#include "kernel/serial.hpp"
#include "kernel/time/rtc.h"
#include "kernel/time/tz.h"
#include "kernel/ui/canvas.h"
#include "kernel/ui/raf.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/huitokens.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"
#include "kernel/ui/widgets/button.h"
#include "kernel/ui/widgets/label.h"
#include "kernel/ui/widgets/radiogroup.h"
#include "kernel/ui/widgets/spinner.h"
#include "kernel/ui/widgets/textinput.h"
#include "kernel/vpn/shadowsocks.h"
#include "kernel/vpn/wireguard.h"
#include "kernel/wifi/wifi.h"

// OOBE wizard — widget-strict rewrite (user directive 2026-11-29):
// interactive content renders through kernel/ui/widgets only, step
// queue is dynamic: choosing Bluetooth audio inserts a device-scan
// step, choosing Wi-Fi inserts a network-scan step (7 -> up to 9
// windows). Language applies live on selection through i18nchange;
// strings resolve through kernel/lang tables generated from
// lang/db/*.json. Accounts register into the system SQL database.
// Mouse cursor renders on top and clicks hit-test widget rows.

namespace hype::oobe {

    namespace {

        // extended step set — scan steps join the queue conditionally
        enum class WStep : hcpp::u8 {
            Language = 0, Timezone, Audio, BtScan, Network, WifiScan,
            User, Vpn, Identity, Done
        };

        constexpr hcpp::u32 max_steps = 9;
        WStep queue[max_steps] = {};
        hcpp::u32 queue_len = 0;
        hcpp::u32 queue_pos = 0;
        bool bt_chosen = false;
        bool wifi_chosen = false;

        void queue_rebuild() noexcept {
            // base sequence; scan steps inserted by advance() decisions
            queue[0] = WStep::Language;
            queue[1] = WStep::Timezone;
            queue[2] = WStep::Audio;
            queue_len = 3;
            if (bt_chosen) queue[queue_len++] = WStep::BtScan;
            queue[queue_len++] = WStep::Network;
            if (wifi_chosen) queue[queue_len++] = WStep::WifiScan;
            queue[queue_len++] = WStep::User;
            queue[queue_len++] = WStep::Vpn;
            queue[queue_len++] = WStep::Identity;
        }

        const char* const languages[] = {
            "English", "Русский", "Deutsch", "Français", "Español",
            "Português",
        };
        constexpr hcpp::u32 lang_count = 6;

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
        // minutes offset matching the table above — Mumbai is the only
        // half-hour zone in the list
        const hcpp::i16 tz_offset_min[26] = {
            -720, -660, -600, -540, -480, -420, -360, -300, -240, -180,
            -120, -60, 0, 60, 120, 180, 240, 300, 330, 360, 420, 480,
            540, 600, 660, 720,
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

        bool active = false;
        bool dirty = true;
        hcpp::u32 anim_tick = 0;

        // widget instances — reused across steps, rebuilt in enter_step
        ui::RadioGroup radio;
        ui::TextInput inputs[3];
        ui::Button btn_next;
        ui::Button btn_back;
        ui::Label lbl_title;
        ui::Label lbl_caption;
        ui::Label lbl_status;
        ui::Spinner spinner;
        hcpp::u32 field_count = 0;
        hcpp::u32 focus_field = 0;
        bool has_list = false;
        bool scanning = false;

        WStep current() noexcept { return queue[queue_pos]; }

        // scan result tables rendered as radio options — rebuilt on tick
        char scan_labels[16][40];
        hcpp::u32 scan_count = 0;

        void scan_refresh() noexcept {
            scan_count = 0;
            radio = ui::RadioGroup{};
            if (current() == WStep::BtScan) {
                const hcpp::u32 n = bt::bt_device_count();
                for (hcpp::u32 i = 0; i < n && i < 8; ++i) {
                    const bt::BtDevice* d = bt::bt_device_at(i);
                    if (d == nullptr) break;
                    hcpp::u32 k = 0;
                    for (hcpp::u32 j = 0; d->name[j] != '\0' && k + 1 < 40; ++j)
                        scan_labels[scan_count][k++] = d->name[j];
                    scan_labels[scan_count][k] = '\0';
                    radio.add_option(hcpp::StringView{scan_labels[scan_count]});
                    ++scan_count;
                }
            } else if (current() == WStep::WifiScan) {
                const hcpp::u32 n = wifi::wifi_network_count();
                for (hcpp::u32 i = 0; i < n && i < 8; ++i) {
                    const wifi::WifiNetwork* wn = wifi::wifi_network_at(i);
                    if (wn == nullptr) break;
                    hcpp::u32 k = 0;
                    for (hcpp::u32 j = 0; wn->ssid[j] != '\0' && k + 1 < 40; ++j)
                        scan_labels[scan_count][k++] = wn->ssid[j];
                    scan_labels[scan_count][k] = '\0';
                    radio.add_option(hcpp::StringView{scan_labels[scan_count]});
                    ++scan_count;
                }
            }
        }

        void enter_step() noexcept {
            dirty = true;
            field_count = 0;
            focus_field = 0;
            has_list = false;
            scanning = false;
            radio = ui::RadioGroup{};
            for (hcpp::u32 i = 0; i < 3; ++i) inputs[i] = ui::TextInput{};
            using lang::Msg;
            switch (current()) {
                case WStep::Language:
                    for (hcpp::u32 i = 0; i < lang_count; ++i)
                        radio.add_option(hcpp::StringView{languages[i]});
                    has_list = true;
                    break;
                case WStep::Timezone:
                    for (hcpp::u32 i = 0; i < tz_count; ++i)
                        radio.add_option(hcpp::StringView{timezones[i]});
                    radio.select(15);  // Moscow default
                    radio.set_visible_window(11, 8);
                    has_list = true;
                    break;
                case WStep::Audio:
                    for (hcpp::u32 i = 0; i < audio_count; ++i)
                        radio.add_option(hcpp::StringView{audio_outputs[i]});
                    has_list = true;
                    break;
                case WStep::Network:
                    for (hcpp::u32 i = 0; i < net_count; ++i)
                        radio.add_option(hcpp::StringView{net_options[i]});
                    has_list = true;
                    break;
                case WStep::BtScan:
                    scanning = true;
                    bt::bt_scan_start();
                    scan_refresh();
                    has_list = true;
                    break;
                case WStep::WifiScan:
                    scanning = true;
                    wifi::wifi_scan_start();
                    scan_refresh();
                    has_list = true;
                    break;
                case WStep::User:
                    inputs[0].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeUserPlaceholder)});
                    inputs[1].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeSecretPlaceholder)});
                    inputs[1].set_masked(true);
                    field_count = 2;
                    for (hcpp::u32 i = 0; i < cred_count; ++i)
                        radio.add_option(hcpp::StringView{cred_methods[i]});
                    radio.select(1);
                    has_list = true;
                    break;
                case WStep::Vpn:
                    inputs[0].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeVpnPlaceholder)});
                    field_count = 1;
                    for (hcpp::u32 i = 0; i < vpn_count; ++i)
                        radio.add_option(hcpp::StringView{vpn_options[i]});
                    has_list = true;
                    break;
                case WStep::Identity:
                    inputs[0].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeHostPlaceholder)});
                    inputs[1].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeDomainPlaceholder)});
                    inputs[2].set_placeholder(
                        hcpp::StringView{lang::i18n_text(Msg::OobeGeoPlaceholder)});
                    field_count = 3;
                    break;
                default: break;
            }
            btn_next.set_label(hcpp::StringView{
                lang::i18n_text(current() == WStep::Identity
                                    ? Msg::OobeFinish : Msg::OobeNext)});
            btn_back.set_label(hcpp::StringView{lang::i18n_text(Msg::OobeBack)});
        }

        lang::Msg title_for(WStep s) noexcept {
            using lang::Msg;
            switch (s) {
                case WStep::Language: return Msg::OobeTitleLang;
                case WStep::Timezone: return Msg::OobeTitleTz;
                case WStep::Audio: return Msg::OobeTitleAudio;
                case WStep::Network: return Msg::OobeTitleNet;
                case WStep::BtScan: return Msg::OobeTitleBtScan;
                case WStep::WifiScan: return Msg::OobeTitleWifiScan;
                case WStep::User: return Msg::OobeTitleUser;
                case WStep::Vpn: return Msg::OobeTitleVpn;
                case WStep::Identity: return Msg::OobeTitleIdentity;
                default: return Msg::OobeTitleLang;
            }
        }

        // ---- cyberpunk procedural background (unchanged aesthetic) ----
        void paint_background(ui::Canvas& canvas, const ui::Rect& screen) noexcept {
            const ui::Theme& theme = ui::theme_active();
            canvas.fill_rect(screen, canvas.color(theme.bg));
            const hcpp::i32 horizon = screen.h * 2 / 5;
            const hcpp::u32 glow = canvas.color(theme.accent);
            for (hcpp::i32 i = 0; i < 4; ++i) {
                canvas.fill_rect_alpha(
                    ui::Rect{0, horizon - 6 + i * 3, screen.w, 2}, glow,
                    static_cast<hcpp::u8>(26 - i * 5));
            }
            const hcpp::u32 grid = canvas.color(theme.border_strong);
            hcpp::i32 y = horizon + ((anim_tick / 2) % 24);
            hcpp::i32 gap = 10;
            while (y < screen.h) {
                canvas.fill_rect_alpha(ui::Rect{0, y, screen.w, 1}, grid, 30);
                y += gap;
                gap += gap / 2 + 2;
            }
            const hcpp::i32 cx = screen.w / 2;
            for (hcpp::i32 i = -10; i <= 10; ++i) {
                canvas.draw_line(cx + i * 20, horizon,
                                 cx + i * (screen.w / 8), screen.h, grid);
            }
            const hcpp::u32 dark = canvas.color(0x000000);
            for (hcpp::i32 sy = 0; sy < screen.h; sy += 4)
                canvas.fill_rect_alpha(ui::Rect{0, sy, screen.w, 1}, dark, 34);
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

        void draw_text(ui::Canvas& canvas, hcpp::i32 x, hcpp::i32 y,
                       hcpp::StringView text, hcpp::u32 rgb, hcpp::u32 px) noexcept {
            if (!hype::font::hypefont_ready()) return;
            draw_text_sdf_styled(canvas, x, y, text, rgb, px, 96, false);
        }

        void persist_step() noexcept {
            char key[24];
            hcpp::u32 kn = 0;
            const char* pre = "oobe.step";
            for (hcpp::u32 i = 0; pre[i] != '\0'; ++i) key[kn++] = pre[i];
            key[kn++] = static_cast<char>('0' + queue_pos);
            key[kn] = '\0';
            switch (current()) {
                case WStep::Language:
                    cfg::settings_set("oobe.lang", languages[radio.selected()]);
                    break;
                case WStep::Timezone: {
                    cfg::settings_set("oobe.tz", timezones[radio.selected()]);
                    // numeric offset drives the system clock display
                    char off[8];
                    hcpp::i32 v = tz_offset_min[radio.selected()];
                    hcpp::u32 n = 0;
                    if (v < 0) { off[n++] = '-'; v = -v; }
                    char tmp[8];
                    hcpp::u32 tn = 0;
                    do { tmp[tn++] = static_cast<char>('0' + v % 10); v /= 10; }
                    while (v != 0);
                    while (tn != 0) off[n++] = tmp[--tn];
                    off[n] = '\0';
                    cfg::settings_set("oobe.tzoffset", off);
                    time::tz_apply_settings();
                    break;
                }
                case WStep::Audio:
                    cfg::settings_set("oobe.audio", audio_outputs[radio.selected()]);
                    break;
                case WStep::Network:
                    cfg::settings_set("oobe.net", net_options[radio.selected()]);
                    break;
                case WStep::BtScan:
                    if (scan_count != 0)
                        cfg::settings_set("oobe.btdevice",
                                          scan_labels[radio.selected()]);
                    break;
                case WStep::WifiScan:
                    if (scan_count != 0)
                        cfg::settings_set("oobe.wifissid",
                                          scan_labels[radio.selected()]);
                    break;
                case WStep::User:
                case WStep::Vpn:
                case WStep::Identity:
                default: break;
            }
        }

        void enroll_user_step() noexcept {
            if (inputs[0].length() == 0) return;
            hcpp::StringView name(inputs[0].data(), inputs[0].length());
            hcpp::u32 uid = hello::hello_find_user(name);
            if (uid == 0) uid = hello::hello_register_user(name);
            if (uid == 0) return;
            hello::HelloMethod method = hello::HelloMethod::PinCode;
            if (radio.selected() == 1) method = hello::HelloMethod::Password;
            else if (radio.selected() == 2) method = hello::HelloMethod::PasskeyFlash;
            if (inputs[1].length() != 0)
                hello::hello_enroll(uid, method, inputs[1].data(),
                                    inputs[1].length());
            // register into the system SQL database (user directive) —
            // users(uid, name, method, created) row
            char created[20];
            if (!time::rtc_format(created)) {
                const char* fallback = "unknown";
                hcpp::u32 i = 0;
                for (; fallback[i] != '\0'; ++i) created[i] = fallback[i];
                created[i] = '\0';
            }
            db::sql_insert_user(uid, inputs[0].data(),
                                hello::hello_method_name(method), created);
            serial::write("oobe enroll+sql uid=");
            serial::write_dec32(uid);
            serial::write("\r\n");
        }

        void advance() noexcept {
            if (current() == WStep::User) enroll_user_step();
            // capture dynamic-branch decisions before persisting
            if (current() == WStep::Audio)
                bt_chosen = radio.selected() == 1;
            if (current() == WStep::Network)
                wifi_chosen = radio.selected() == 1;
            persist_step();
            if (current() == WStep::Identity) {
                cfg::settings_set("oobe.done", "1");
                serial::write_line("oobe done=1");
                active = false;
                return;
            }
            queue_rebuild();
            // reposition: find the step after the one just completed
            ++queue_pos;
            if (queue_pos >= queue_len) queue_pos = queue_len - 1;
            enter_step();
        }

        void paint(hcpp::graphics::Framebuffer& fb) noexcept {
            ui::Canvas canvas(fb);
            const ui::Theme& theme = ui::theme_active();
            const ui::Rect screen{0, 0, static_cast<hcpp::i32>(fb.width()),
                                  static_cast<hcpp::i32>(fb.height())};
            paint_background(canvas, screen);
            const hcpp::i32 cw = 560;
            const hcpp::i32 ch = 520;
            const ui::Rect card{(screen.w - cw) / 2, (screen.h - ch) / 2, cw, ch};
            ui::hui::draw_shadow(canvas, card, 6, ui::hui::HuiShadowLevel::Lg);
            canvas.fill_rounded_rect(card, 6, canvas.color(theme.card));
            canvas.stroke_rounded_rect(card, 6, canvas.color(theme.border_strong));
            canvas.fill_rect(ui::Rect{card.x + 2, card.y + 1, card.w - 4, 2},
                             canvas.color(theme.accent));

            hcpp::i32 y = card.y + 28;
            // caption: localized "Setup — step X of N"
            char caption[64];
            hcpp::u32 cn = 0;
            const char* pre = lang::i18n_text(lang::Msg::OobeSetupStep);
            for (hcpp::u32 i = 0; pre[i] != '\0' && cn + 8 < sizeof(caption); ++i)
                caption[cn++] = pre[i];
            caption[cn++] = ' ';
            caption[cn++] = static_cast<char>('0' + queue_pos);
            caption[cn++] = ' ';
            caption[cn++] = 'o';
            caption[cn++] = 'f';
            caption[cn++] = ' ';
            caption[cn++] = static_cast<char>('0' + queue_len);
            caption[cn] = '\0';
            draw_text(canvas, card.x + 32, y, hcpp::StringView{caption, cn},
                      canvas.color(theme.muted_fg), 12);
            y += 26;

            // progress segments — count follows the dynamic queue
            const hcpp::i32 seg_w = (card.w - 64 - static_cast<hcpp::i32>(queue_len - 1) * 6) /
                                    static_cast<hcpp::i32>(queue_len);
            for (hcpp::u32 i = 0; i < queue_len; ++i) {
                const ui::Rect seg{card.x + 32 + static_cast<hcpp::i32>(i) * (seg_w + 6),
                                   y, seg_w, 4};
                canvas.fill_rounded_rect(
                    seg, 2,
                    canvas.color(i <= queue_pos ? theme.accent : theme.border));
            }
            y += 22;

            draw_text(canvas, card.x + 32, y,
                      hcpp::StringView{lang::i18n_text(title_for(current()))},
                      canvas.color(theme.fg), 22);
            y += 44;

            hcpp::i32 content_y = y;
            const hcpp::i32 row_h = 34;

            // list widget — scan windows scroll around the selection
            if (has_list && radio.option_count() != 0) {
                if (current() == WStep::Timezone) {
                    hcpp::u32 sel = radio.selected();
                    hcpp::u32 first = sel > 4 ? sel - 4 : 0;
                    if (first + 8 > radio.option_count())
                        first = radio.option_count() - 8;
                    radio.set_visible_window(first, 8);
                }
                const hcpp::u32 rows = radio.option_count() > 8 ? 8
                                       : radio.option_count();
                const ui::Rect list_rect{card.x + 32, content_y, card.w - 64,
                                         static_cast<hcpp::i32>(rows) * row_h};
                radio.layout_tree(list_rect);
                radio.paint_tree(canvas);
                content_y += static_cast<hcpp::i32>(rows) * row_h + 8;
            }

            // scan status line + spinner
            if (scanning) {
                spinner.set_phase(static_cast<hcpp::u8>((anim_tick / 4) % 12));
                spinner.layout_tree(ui::Rect{card.x + 32, content_y, 20, 20});
                spinner.paint_tree(canvas);
                const char* st = scan_count == 0
                    ? lang::i18n_text(lang::Msg::OobeScanning)
                    : (current() == WStep::BtScan
                           ? lang::i18n_text(lang::Msg::OobeSelectDevice)
                           : lang::i18n_text(lang::Msg::OobeSelectNetwork));
                draw_text(canvas, card.x + 60, content_y + 2,
                          hcpp::StringView{st}, canvas.color(theme.muted_fg), 13);
                content_y += 30;
            }

            // text input widgets
            for (hcpp::u32 i = 0; i < field_count; ++i) {
                inputs[i].set_focused(i == focus_field);
                inputs[i].layout_tree(ui::Rect{card.x + 32, content_y,
                                               card.w - 64, 34});
                inputs[i].paint_tree(canvas);
                content_y += 44;
            }

            // buttons through the widget class
            const ui::Rect next_r{card.x + card.w - 32 - 120,
                                  card.y + card.h - 56, 120, 36};
            btn_next.layout_tree(next_r);
            btn_next.paint_tree(canvas);
            const ui::Rect back_r{card.x + 32, card.y + card.h - 56, 100, 36};
            btn_back.layout_tree(back_r);
            btn_back.paint_tree(canvas);

            // clock bottom-right — timezone-adjusted local time
            hype::time::RtcTime now{};
            if (hype::time::rtc_now_local(now) &&
                hype::font::hypefont_ready()) {
                char clk[6];
                clk[0] = static_cast<char>('0' + (now.hour / 10) % 10);
                clk[1] = static_cast<char>('0' + now.hour % 10);
                clk[2] = ':';
                clk[3] = static_cast<char>('0' + (now.minute / 10) % 10);
                clk[4] = static_cast<char>('0' + now.minute % 10);
                clk[5] = '\0';
                draw_text(canvas, screen.w - 110, screen.h - 46,
                          hcpp::StringView{clk, 5}, canvas.color(theme.accent), 20);
            }

            // mouse cursor on top of everything — cyberpunk wizard is
            // pointer-driven too
            input::cursor_draw(fb);
        }

    }  // namespace

    namespace {
        // raf-driven background animation: scrolls the neon grid and
        // requests the repaint — re-registers itself every frame,
        // exactly the Chromium animation loop pattern
        void bg_anim_frame(hcpp::u64, void*) noexcept {
            ++anim_tick;
            dirty = true;
            ui::raf_request(bg_anim_frame, nullptr);
        }
    }

    bool oobe_needed() noexcept {
        return !cfg::settings_get_bool("oobe.done");
    }

    void oobe_begin(hcpp::graphics::Framebuffer&) noexcept {
        bt_chosen = false;
        wifi_chosen = false;
        queue_rebuild();
        queue_pos = 0;
        active = true;
        enter_step();
        ui::raf_request(bg_anim_frame, nullptr);
        serial::write_line("oobe begin=language");
    }

    bool oobe_active() noexcept { return active; }

    void oobe_frame(hcpp::graphics::Framebuffer& fb) noexcept {
        if (!active) return;
        ++anim_tick;
        // cursor cycle: erase the sprite at its previous position
        // before any repaint, then poll movement; the fresh draw
        // happens inside paint() so the pointer never leaves trails
        input::cursor_erase(fb);
        input::cursor_poll();
        ui::raf_pump(anim_tick + 1);
        // scan steps repaint continuously while results stream in;
        // other steps repaint on interaction only (TCG cost)
        if (scanning && (anim_tick % 30) == 0) {
            scan_refresh();
            dirty = true;
        }
        // cursor movement alone must trigger a cursor redraw — paint
        // skips the full pass when clean, so draw the sprite directly
        if (dirty) {
            paint(fb);
            dirty = false;
        } else {
            input::cursor_draw(fb);
        }
    }

    bool oobe_handle_char(char ascii) noexcept {
        if (!active) return false;
        // arrows: keyring sentinel bytes 1/2 — route into the radio widget
        if (ascii == 1 || ascii == 2) {
            if (has_list && radio.option_count() != 0) {
                const hcpp::size_t before = radio.selected();
                if (ascii == 1)
                    radio.select(before == 0 ? radio.option_count() - 1
                                             : before - 1);
                else
                    radio.select((before + 1) % radio.option_count());
                // live language switching (user directive point 1):
                // apply the highlighted language immediately
                if (current() == WStep::Language) {
                    lang::i18n_set_active(
                        static_cast<lang::LangId>(radio.selected()));
                    enter_step();  // rebuild widget strings in new language
                    radio.select(static_cast<hcpp::size_t>(
                        static_cast<hcpp::u32>(radio.selected())));
                }
                dirty = true;
            }
            return true;
        }
        if (field_count != 0 && focus_field < field_count) {
            if (ascii == '\t') {
                focus_field = (focus_field + 1) % field_count;
            } else if (ascii == '\n' || ascii == '\r') {
                if (focus_field + 1 < field_count) ++focus_field;
                else advance();
            } else if (ascii == '\b') {
                inputs[focus_field].backspace();
            } else {
                inputs[focus_field].push_char(ascii);
            }
            dirty = true;
            return true;
        }
        if (ascii == '\n' || ascii == '\r') {
            advance();
            return true;
        }
        return false;
    }

    bool oobe_handle_key(hcpp::u16 code) noexcept {
        if (!active) return false;
        if (code == 72) return oobe_handle_char(1);  // up
        if (code == 80) return oobe_handle_char(2);  // down
        if (code == 28) {                            // enter
            advance();
            return true;
        }
        return false;
    }

    bool oobe_handle_click(hcpp::i32 x, hcpp::i32 y) noexcept {
        if (!active) return false;
        // hit-test radio rows: widget bounds + row height arithmetic
        if (has_list && radio.option_count() != 0) {
            const ui::Rect b = radio.bounds();
            if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) {
                const hcpp::i32 row_h = b.h /
                    static_cast<hcpp::i32>(radio.option_count() > 8 ? 8
                                           : radio.option_count());
                const hcpp::i32 row = (y - b.y) / (row_h != 0 ? row_h : 1);
                const hcpp::u32 idx = radio.first_visible() +
                                      static_cast<hcpp::u32>(row);
                if (row >= 0 && idx < radio.option_count()) {
                    radio.select(idx);
                    if (current() == WStep::Language) {
                        lang::i18n_set_active(
                            static_cast<lang::LangId>(idx));
                        enter_step();
                    }
                    dirty = true;
                    return true;
                }
            }
        }
        // hit-test buttons: next/back widget bounds
        const ui::Rect nb = btn_next.bounds();
        if (x >= nb.x && x < nb.x + nb.w && y >= nb.y && y < nb.y + nb.h) {
            advance();
            return true;
        }
        const ui::Rect bb = btn_back.bounds();
        if (x >= bb.x && x < bb.x + bb.w && y >= bb.y && y < bb.y + bb.h) {
            if (queue_pos != 0) {
                --queue_pos;
                enter_step();
            }
            return true;
        }
        // text inputs focus by click
        for (hcpp::u32 i = 0; i < field_count; ++i) {
            const ui::Rect ib = inputs[i].bounds();
            if (x >= ib.x && x < ib.x + ib.w && y >= ib.y && y < ib.y + ib.h) {
                focus_field = i;
                dirty = true;
                return true;
            }
        }
        return active;
    }

}  // namespace hype::oobe
