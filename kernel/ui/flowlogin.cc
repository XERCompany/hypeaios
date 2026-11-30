#include "kernel/ui/flowlogin.h"

#include "kernel/flowlogin.h"
#include "kernel/font/hypetext.h"
#include "kernel/functionemitkeys.h"
#include "kernel/gfx/hypegfx.h"
#include "kernel/input/scancode.h"
#include "kernel/serial.hpp"
#include "kernel/time/rtc.h"
#include "kernel/ui/canvas.h"
#include "kernel/ui/flex.h"
#include "kernel/ui/huitokens.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/overlays/overlay.h"
#include "kernel/ui/text_render.h"
#include "kernel/ui/theme.h"
#include "kernel/ui/uiscale.h"
#include "kernel/lang/i18n.h"
#include "kernel/ui/widget_tree.h"
#include "kernel/ui/widgets/button.h"
#include "kernel/ui/widgets/inputotp.h"
#include "kernel/ui/widgets/label.h"
#include "kernel/ui/widgets/panel.h"
#include "kernel/oobe/bg.h"
#include "kernel/time/tz.h"
#include "kernel/userservice.h"
#include "kernel/hello/hellostore.h"

namespace hype::ui::flowlogin {

    namespace {

        enum class Mode : hcpp::u8 { SignIn, RegisterName, RegisterPin };
        Mode mode = Mode::SignIn;
        char reg_name[24] = {};
        hcpp::u32 reg_len = 0;
        char method_label_text[96] = "method: PIN \xE2\x80\x94 enter code, press Enter";
        State screen_state = State::Hidden;
        hello::HelloResult last_submit = hello::HelloResult::NotEnrolled;
        hcpp::u32 user_uid = 0;
        hcpp::u32 session_uid = 0;
        char session_name[32] = {};
        char user_label_text[64] = "user: -";
        hello::HelloMethod method = hello::HelloMethod::PinCode;
        hcpp::u32 selected_index = 0;
        hcpp::u32 listed_users = 0;
        hcpp::graphics::Framebuffer* screen_fb = nullptr;
        bool keys_hooked = false;

        Panel window;
        Flex column{FlexDirection::Column};
        Label user_label;
        Label method_label;
        InputOTP secret{4};
        Button sign_in;
        OverlayHost overlays;
        WidgetTree tree;
        bool built = false;

        void refresh_method_label() noexcept {
            const char* hint = "";
            switch (method) {
                case hello::HelloMethod::PinCode:
                    hint = lang::i18n_text(lang::Msg::GreeterMethodPin); break;
                case hello::HelloMethod::Password:
                    hint = lang::i18n_text(lang::Msg::GreeterMethodPassword); break;
                default:
                    hint = lang::i18n_text(lang::Msg::GreeterMethodNone); break;
            }
            hcpp::size_t i = 0;
            for (; hint[i] != '\0' && i + 1 < sizeof(method_label_text); ++i)
                method_label_text[i] = hint[i];
            method_label_text[i] = '\0';
            method_label.set_text(method_label_text);
        }

        void cycle_method() noexcept {
            switch (method) {
                case hello::HelloMethod::PinCode: method = hello::HelloMethod::Password; break;
                case hello::HelloMethod::Password: method = hello::HelloMethod::PasskeyFlash; break;
                case hello::HelloMethod::PasskeyFlash: method = hello::HelloMethod::BioSmart; break;
                default: method = hello::HelloMethod::PinCode; break;
            }
            secret.clear();
            refresh_method_label();
        }

        // Picks the first enrolled method for the selected user so the
        // greeter never offers a credential the user does not have.
        void pick_enrolled_method(hcpp::u32 uid) noexcept {
            const hcpp::u32 mask = hello::hello_methods(uid);
            if ((mask & (1u << static_cast<hcpp::u32>(hello::HelloMethod::PinCode))) != 0) {
                method = hello::HelloMethod::PinCode;
            } else if ((mask & (1u << static_cast<hcpp::u32>(hello::HelloMethod::Password))) != 0) {
                method = hello::HelloMethod::Password;
            } else if ((mask & (1u << static_cast<hcpp::u32>(hello::HelloMethod::PasskeyFlash))) != 0) {
                method = hello::HelloMethod::PasskeyFlash;
            } else if ((mask & (1u << static_cast<hcpp::u32>(hello::HelloMethod::BioSmart))) != 0) {
                method = hello::HelloMethod::BioSmart;
            }
            refresh_method_label();
        }

        void select_user(hcpp::u32 index) noexcept {
            char name[32] = {};
            const hcpp::u32 uid = hello::hello_user_at(index, name, sizeof(name));
            if (uid == 0) {
                return;
            }
            selected_index = index;
            hcpp::size_t len = 0;
            while (name[len] != '\0') ++len;
            set_user(uid, hcpp::StringView{name, len});
            user_label.set_text(user_label_text);
            pick_enrolled_method(uid);
        }

        void cycle_user(bool forward) noexcept {
            if (listed_users == 0) {
                return;
            }
            hcpp::u32 next = selected_index;
            if (forward) {
                next = (next + 1) % listed_users;
            } else {
                next = next == 0 ? listed_users - 1 : next - 1;
            }
            select_user(next);
        }

        void build() noexcept {
            if (built) {
                return;
            }
            const Theme& theme = theme_active();
            window.set_title("Sign in to HypeAI OS");

            column.set_padding(Insets::uniform(
                static_cast<hcpp::i32>(theme.spacing_lg) + 4));
            column.set_spacing(static_cast<hcpp::i32>(theme.spacing_md));
            column.set_cross_align(CrossAlign::Stretch);

            user_label.set_text(user_label_text);
            method_label.set_text(method_label_text);
            method_label.set_color(LabelColor::Muted);

            secret.set_focused(true);

            sign_in.set_label(lang::i18n_text(lang::Msg::GreeterSignIn));
            sign_in.set_style(ButtonStyle::Accent);

            column.add_child(&user_label);
            column.add_child(&method_label);
            column.add_child(&secret);
            column.add_child(&sign_in);
            window.add_child(&column);
            tree.set_root(&window);
            built = true;
        }

        void on_key(void*, const input::InputEvent& event) noexcept {
            if (event.type != input::InputEventType::Key ||
                event.value != static_cast<hcpp::u32>(input::KeyState::Pressed)) {
                return;
            }
            // Arrow up/down cycle the user list in sign-in mode; all
            // other keys flow through the character path.
            if (mode == Mode::SignIn && screen_state == State::Shown &&
                (event.code == 72 || event.code == 80)) {
                cycle_user(event.code == 80);
                serial::write_line("ui login user=cycled");
                if (screen_fb != nullptr) repaint(*screen_fb);
                return;
            }
            handle_char(input::scancode_last_ascii());
        }

    }  // namespace

    bool set_user(hcpp::u32 uid, hcpp::StringView name) noexcept {
        if (name.empty()) {
            return false;
        }
        user_uid = uid;
        hcpp::size_t pos = 0;
        const char* ul = lang::i18n_text(lang::Msg::GreeterUserLabel);
        for (hcpp::size_t i = 0; ul[i] != '\0' && pos + 1 < sizeof(user_label_text);
             ++i) {
            user_label_text[pos++] = ul[i];
        }
        if (pos + 2 < sizeof(user_label_text)) {
            user_label_text[pos++] = ':';
            user_label_text[pos++] = ' ';
        }
        for (hcpp::size_t i = 0; i < name.size() && pos + 1 < sizeof(user_label_text);
             ++i) {
            user_label_text[pos++] = name[i];
        }
        user_label_text[pos] = '\0';
        user_label.set_text(user_label_text);
        bool same = name.size() + 1 < sizeof(session_name);
        if (same) {
            for (hcpp::size_t i = 0; i < name.size(); ++i) {
                if (session_name[i] != name[i]) {
                    same = false;
                    break;
                }
            }
            same = same && session_name[name.size()] == '\0';
        }
        if (session_uid == 0 || !same) {
            session_uid = users::users_create(
                name,
                security::capability_read | security::capability_write |
                    security::capability_execute);
            hcpp::size_t j = 0;
            for (; j < name.size() && j + 1 < sizeof(session_name); ++j) {
                session_name[j] = name[j];
            }
            session_name[j] = '\0';
        }
        return true;
    }

    void repaint(hcpp::graphics::Framebuffer& framebuffer) noexcept {
        Canvas canvas(framebuffer);
        const Theme& theme = theme_active();
        const Rect screen{0, 0, static_cast<hcpp::i32>(framebuffer.width()),
                          static_cast<hcpp::i32>(framebuffer.height())};
        // redesign: the greeter now sits on the same rotating circuit
        // board as the OOBE — one cyberpunk identity across the system
        oobe::bg::blit_cache(canvas, screen);

        // Clock + date header: large TTF time centered in the upper
        // third, Windows-11-style, with the date underneath and the
        // OS brand small at the bottom edge.
        if (hype::font::hypefont_ready()) {
            hype::time::RtcTime now{};
            if (hype::time::rtc_now_local(now)) {
                char clock_text[8] = {};
                clock_text[0] = static_cast<char>('0' + (now.hour / 10) % 10);
                clock_text[1] = static_cast<char>('0' + now.hour % 10);
                clock_text[2] = ':';
                clock_text[3] = static_cast<char>('0' + (now.minute / 10) % 10);
                clock_text[4] = static_cast<char>('0' + now.minute % 10);
                clock_text[5] = '\0';
                const hcpp::u32 clock_px = 64;
                const hcpp::StringView cv{clock_text, 5};
                const hcpp::i32 cw = hype::font::text_measure(cv, clock_px);
                // Adaptive clock placement: the header block must never
                // collide with the centered sign-in card (the avatar
                // straddles the card's top edge, so reserve its radius).
                // On short screens (768p and below) h/5 pushes the date
                // straight into the avatar — clamp the block above the
                // card instead.
                const hcpp::i32 card_top =
                    (screen.h - 340) / 2;
                const hcpp::i32 clock_h = static_cast<hcpp::i32>(
                    hype::font::text_line_height(clock_px));
                const hcpp::i32 block_h = clock_h + 6 + 24;  // clock+gap+date
                hcpp::i32 cy = screen.h / 5;
                const hcpp::i32 max_cy = card_top - 24 - block_h - 12;
                if (cy > max_cy) cy = max_cy;
                if (cy < 16) cy = 16;
                draw_text_sdf_styled(canvas, screen.w / 2 - cw / 2, cy, cv,
                                     canvas.color(theme.primary), clock_px, 96,
                                     false);
                static const char* const month_names[] = {
                    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
                char date_text[24] = {};
                hcpp::u32 dp = 0;
                const char* mn = month_names[(now.month > 0 && now.month <= 12)
                                                 ? now.month - 1 : 0];
                for (hcpp::u32 i = 0; mn[i] != '\0' && dp + 1 < sizeof(date_text); ++i)
                    date_text[dp++] = mn[i];
                date_text[dp++] = ' ';
                date_text[dp++] = static_cast<char>('0' + (now.day / 10) % 10);
                date_text[dp++] = static_cast<char>('0' + now.day % 10);
                date_text[dp] = '\0';
                const hcpp::u32 date_px = 18;
                hcpp::size_t dl = 0;
                while (date_text[dl] != '\0') ++dl;
                const hcpp::StringView dv{date_text, dl};
                const hcpp::i32 dw = hype::font::text_measure(dv, date_px);
                const hcpp::i32 dy = cy + static_cast<hcpp::i32>(
                    hype::font::text_line_height(clock_px)) + 6;
                draw_text_sdf_styled(canvas, screen.w / 2 - dw / 2, dy, dv,
                                     canvas.color(theme.muted_fg), date_px,
                                     96, false);
            }
            const char brand[] = "HypeAI OS";
            hcpp::size_t bl = 0;
            while (brand[bl] != '\0') ++bl;
            const hcpp::StringView bv{brand, bl};
            const hcpp::u32 brand_px = 14;
            const hcpp::i32 bw = hype::font::text_measure(bv, brand_px);
            draw_text_sdf_styled(canvas, screen.w / 2 - bw / 2,
                                 screen.h - 40, bv,
                                 canvas.color(theme.muted_fg), brand_px, 96,
                                 false);
        }

        const Rect window_rect = centered_window(screen, 480, 340);
        // Card backing: elevated surface + hairline border + soft shadow,
        // painted beneath the widget tree so controls sit on a clearly
        // separated surface regardless of their own backgrounds.
        hui::draw_shadow(canvas, window_rect, 12, hui::HuiShadowLevel::Lg);
        canvas.fill_rounded_rect(window_rect, 12,
                            canvas.color(rui_lift(theme.card, 4)));
        canvas.stroke_rounded_rect(window_rect, 12,
                              canvas.color(theme.border_strong));
        tree.layout_root(window_rect);
        tree.paint_tree(canvas);

        // Avatar badge straddling the card's top edge: accent circle +
        // user monogram on a soft shadow puck.
        const hcpp::i32 av_r = ui_px(22);
        const hcpp::i32 av_cx = window_rect.x + window_rect.w / 2;
        const hcpp::i32 av_cy = window_rect.y;
        hui::draw_shadow(canvas,
                         Rect{av_cx - av_r, av_cy - av_r, av_r * 2,
                              av_r * 2},
                         av_r, hui::HuiShadowLevel::Md);
        canvas.fill_circle(av_cx, av_cy, av_r, canvas.color(theme.accent));
        canvas.stroke_circle(av_cx, av_cy, av_r,
                             canvas.color(theme.accent_hover));
        char mono[2] = {'U', '\0'};
        for (hcpp::size_t i = 6; i < sizeof(user_label_text) &&
                                 user_label_text[i] != '\0'; ++i) {
            char c = user_label_text[i];
            if (c >= 'a' && c <= 'z') {
                c = static_cast<char>(c - 'a' + 'A');
            }
            if (c >= 'A' && c <= 'Z') {
                mono[0] = c;
                break;
            }
        }
        const hcpp::u32 mono_px = static_cast<hcpp::u32>(av_r);
        if (hype::font::hypefont_ready()) {
            const hcpp::StringView mv{mono, 1};
            const hcpp::i32 tw = hype::font::text_measure(mv, mono_px);
            const hcpp::i32 line = static_cast<hcpp::i32>(
                hype::font::text_line_height(mono_px));
            draw_text_sdf_styled(canvas, av_cx - tw / 2, av_cy - line / 2,
                                 mv, canvas.color(theme.accent_fg),
                                 mono_px, 96, false);
        }
        overlays.paint_overlays(canvas, screen);
    }

    hcpp::u32 show(hcpp::graphics::Framebuffer& framebuffer) noexcept {
        if (!framebuffer.valid()) {
            return 0;
        }
        build();
        // NOTE: no direct subscribe_keys hook here — key events run in
        // IRQ context, and handle_char repaints the full screen (far too
        // much work for IRQ, and the reason greeter input appeared
        // dead). The main loop pumps keyring ascii into
        // session_handle_char in main-loop context instead.
        (void)keys_hooked;
        screen_fb = &framebuffer;
        screen_state = State::Shown;
        secret.clear();
        secret.set_focused(true);
        overlays.close();
        overlays.toasts().clear();
        users::login_reset();
        reg_len = 0;
        reg_name[0] = '\0';
        if (hello::hello_user_count() == 0) {
            mode = Mode::RegisterName;
            listed_users = 0;
            user_label.set_text("welcome \xE2\x80\x94 create your user");
            method_label.set_text("enter a username, press Enter");
            serial::write_line("ui login register=required");
        } else {
            mode = Mode::SignIn;
            listed_users = hello::hello_user_count();
            selected_index = 0;
            select_user(listed_users != 0 ? listed_users - 1 : 0);
            refresh_method_label();
        }
        if (session_uid != 0) {
            users::login_begin(session_uid);
        }
        repaint(framebuffer);
        serial::write_line("ui login=shown");
        return widget_count(window);
    }

    bool handle_char(char ascii) noexcept {
        if (screen_state != State::Shown) {
            return false;
        }
        if (overlays.handle_key(ascii)) {
            if (screen_fb != nullptr && screen_state == State::Shown) {
                repaint(*screen_fb);
            }
            return true;
        }
        bool consumed = true;
        if (mode == Mode::RegisterName) {
            if (ascii == '\n' || ascii == '\r') {
                if (reg_len != 0) {
                    mode = Mode::RegisterPin;
                    method_label.set_text("choose a PIN code (4+ digits), Enter");
                    secret.clear();
                }
            } else if (ascii == '\b') {
                if (reg_len != 0) reg_name[--reg_len] = '\0';
                user_label.set_text(reg_len != 0 ? reg_name : "enter a username, press Enter");
            } else if (ascii >= 32 && ascii < 127 && reg_len + 1 < sizeof(reg_name)) {
                reg_name[reg_len++] = ascii;
                reg_name[reg_len] = '\0';
                user_label.set_text(reg_name);
            }
            if (screen_fb != nullptr) repaint(*screen_fb);
            return true;
        }
        if (mode == Mode::RegisterPin) {
            if (ascii == '\n' || ascii == '\r') {
                if (secret.length() >= 4) {
                    const hcpp::u32 uid = hello::hello_register_user(
                        hcpp::StringView{reg_name, reg_len});
                    if (uid != 0 &&
                        hello::hello_enroll(uid, hello::HelloMethod::PinCode,
                                            secret.data(), secret.length())) {
                        // Passkey flash enrolment: when the device token
                        // secret exists the user can later sign in with
                        // the flash key alone — enrol it right away.
                        hcpp::u8 token[16] = {};
                        if (hello::store::device_secret(token)) {
                            (void)hello::hello_enroll(uid, hello::HelloMethod::PasskeyFlash,
                                                      token, sizeof(token));
                        }
                        set_user(uid, hcpp::StringView{reg_name, reg_len});
                        user_label.set_text(user_label_text);
                        listed_users = hello::hello_user_count();
                        serial::write_line("ui login register=created");
                        if (hello::hello_auth(uid, hello::HelloMethod::PinCode,
                                              secret.data(), secret.length()) ==
                            hello::HelloResult::Ok) {
                            screen_state = State::Authenticated;
                            users::login_authenticated();
                            serial::write_line("ui login=ok");
                            return true;
                        }
                        mode = Mode::SignIn;
                        refresh_method_label();
                    } else {
                        overlays.toasts().show("registration failed", ToastKind::Error, "sign in");
                        mode = Mode::RegisterName;
                    }
                }
            } else if (ascii == '\b') {
                consumed = secret.backspace();
            } else {
                consumed = secret.push_char(ascii);
            }
            if (screen_fb != nullptr) repaint(*screen_fb);
            return consumed;
        }
        if (ascii == '\t') {
            cycle_method();
        } else if (ascii == '\n' || ascii == '\r') {
            const hello::HelloResult result = submit();
            if (result == hello::HelloResult::Ok) {
                return true;
            }
        } else if (ascii == '\b') {
            consumed = secret.backspace();
        } else {
            consumed = secret.push_char(ascii);
        }
        if (screen_fb != nullptr && screen_state == State::Shown) {
            repaint(*screen_fb);
        }
        return consumed;
    }

    hello::HelloResult submit() noexcept {
        if (screen_state != State::Shown) {
            return last_submit;
        }
        if (method == hello::HelloMethod::PasskeyFlash) {
            // Flash passkey: the secret lives on the USB token, not in
            // the text field — the field is ignored; auth reads the
            // device-provisioned token secret via the hello store.
            hcpp::u8 token[16] = {};
            if (hello::store::device_secret(token)) {
                last_submit = hello::hello_auth(user_uid, method, token, sizeof(token));
            } else {
                last_submit = hello::HelloResult::NotEnrolled;
            }
        } else {
            last_submit = hello::hello_auth(user_uid, method, secret.data(),
                                            secret.length());
        }
        serial::write("hello auth=");
        serial::write(hello::hello_method_name(method));
        serial::write_char(' ');
        serial::write_line(last_submit == hello::HelloResult::Ok ? "ok"
                                                               : "fail");
        switch (last_submit) {
            case hello::HelloResult::Ok:
                screen_state = State::Authenticated;
                users::login_authenticated();
                serial::write_line("ui login=ok");
                break;
            case hello::HelloResult::LockedOut:
                secret.clear();
                overlays.toasts().show("locked out", ToastKind::Error, "sign in");
                users::login_denied();
                serial::write_line("ui login fail=locked");
                break;
            case hello::HelloResult::BadSecret:
                secret.clear();
                overlays.toasts().show("wrong pin \xE2\x80\x94 try again",
                            ToastKind::Error, "sign in");
                users::login_denied();
                serial::write_line("ui login fail=toast");
                break;
            case hello::HelloResult::NotEnrolled:
                secret.clear();
                overlays.toasts().show("credential not enrolled", ToastKind::Warning,
                            "sign in");
                users::login_denied();
                serial::write_line("ui login fail=toast");
                break;
            case hello::HelloResult::NoCamera:
                secret.clear();
                overlays.toasts().show("no camera present", ToastKind::Warning,
                            "sign in");
                users::login_denied();
                serial::write_line("ui login fail=toast");
                break;
        }
        if (screen_state == State::Shown && session_uid != 0) {
            users::login_begin(session_uid);
        }
        return last_submit;
    }

    State state() noexcept { return screen_state; }

    bool authenticated() noexcept {
        return screen_state == State::Authenticated;
    }

    hello::HelloResult last_result() noexcept { return last_submit; }

    bool handle_click(hcpp::i32 x, hcpp::i32 y) noexcept {
        if (screen_state != State::Shown) return false;
        bool used = false;
        // sign-in button submits — same as pressing Enter
        const Rect sb = sign_in.bounds();
        if (x >= sb.x && x < sb.x + sb.w && y >= sb.y && y < sb.y + sb.h) {
            if (mode == Mode::SignIn) {
                (void)submit();
            }
            used = true;
        }
        // avatar / user label zone cycles through enrolled users
        const Rect ub = user_label.bounds();
        if (!used && x >= ub.x - 40 && x < ub.x + ub.w + 40 &&
            y >= ub.y - 30 && y < ub.y + ub.h + 6) {
            cycle_user(true);
            used = true;
        }
        // method hint line cycles the credential method
        const Rect mb = method_label.bounds();
        if (!used && x >= mb.x && x < mb.x + mb.w + 20 &&
            y >= mb.y - 4 && y < mb.y + mb.h + 4) {
            cycle_method();
            used = true;
        }
        if (used && screen_fb != nullptr && screen_state == State::Shown) {
            repaint(*screen_fb);
        }
        return used;
    }

}  // namespace hype::ui::flowlogin
