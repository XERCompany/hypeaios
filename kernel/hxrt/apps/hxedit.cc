// HxEdit — the OS text editor (.hxer user application).
//
// A real document editor: gap-free linear buffer up to 128 KiB, caret
// movement (arrows/home/end/pageup/down), typing, backspace/delete,
// mouse click-to-position, clipboard (Ctrl+C copies all when there is
// no selection yet — paste inserts at caret), Ctrl+S saves through
// vfs::fs_write. File association: deskicons/hxfiles call
// hxedit_open_file(path) before wm_open("HxEdit") so the editor starts
// with the document loaded.

#include "kernel/hxrt/apps/builtins.h"

#include "kernel/font/hypefont.h"
#include "kernel/font/hypetext.h"
#include "kernel/ui/canvas.h"
#include "kernel/ui/clipboard.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/theme.h"
#include "kernel/vfs/hypefs.h"
#include "kernel/win/xau.h"

namespace hype::hxrt {

    namespace {

        constexpr hcpp::u32 buf_cap = 128 * 1024;
        constexpr hcpp::u32 path_cap = 96;

        char text_buf[buf_cap];
        hcpp::u32 text_len = 0;
        hcpp::u32 caret = 0;
        hcpp::u32 scroll_row = 0;
        char file_path[path_cap] = "HYPEOS://U/untitled.txt";
        bool dirty = false;
        bool mono_face = false;
        char pending_open[path_cap] = {0};

        void str_copy(char* dst, hcpp::u32 cap, const char* src) noexcept {
            hcpp::u32 i = 0;
            while (i + 1 < cap && src[i] != '\0') {
                dst[i] = src[i];
                ++i;
            }
            dst[i] = '\0';
        }

        hcpp::u32 str_len(const char* s) noexcept {
            hcpp::u32 n = 0;
            while (s[n] != '\0') ++n;
            return n;
        }

        // ---- line model -------------------------------------------------
        // Lines are newline-delimited; helpers scan the linear buffer.

        hcpp::u32 line_start_of(hcpp::u32 pos) noexcept {
            while (pos > 0 && text_buf[pos - 1] != '\n') --pos;
            return pos;
        }

        hcpp::u32 line_end_of(hcpp::u32 pos) noexcept {
            while (pos < text_len && text_buf[pos] != '\n') ++pos;
            return pos;
        }

        hcpp::u32 line_index_of(hcpp::u32 pos) noexcept {
            hcpp::u32 idx = 0;
            for (hcpp::u32 i = 0; i < pos && i < text_len; ++i) {
                if (text_buf[i] == '\n') ++idx;
            }
            return idx;
        }

        // Buffer position of row `row` start, or text_len if past end.
        hcpp::u32 pos_of_row(hcpp::u32 row) noexcept {
            hcpp::u32 idx = 0;
            hcpp::u32 pos = 0;
            while (pos < text_len && idx < row) {
                if (text_buf[pos] == '\n') ++idx;
                ++pos;
            }
            return pos;
        }

        hcpp::u32 total_rows() noexcept {
            return line_index_of(text_len) + 1;
        }

        void insert_char(char c) noexcept {
            if (text_len + 1 >= buf_cap) return;
            for (hcpp::u32 i = text_len; i > caret; --i) {
                text_buf[i] = text_buf[i - 1];
            }
            text_buf[caret] = c;
            ++caret;
            ++text_len;
            dirty = true;
        }

        void backspace() noexcept {
            if (caret == 0) return;
            for (hcpp::u32 i = caret - 1; i + 1 < text_len; ++i) {
                text_buf[i] = text_buf[i + 1];
            }
            --caret;
            --text_len;
            dirty = true;
        }

        void del_forward() noexcept {
            if (caret >= text_len) return;
            for (hcpp::u32 i = caret; i + 1 < text_len; ++i) {
                text_buf[i] = text_buf[i + 1];
            }
            --text_len;
            dirty = true;
        }

        void insert_text(const char* s, hcpp::u32 len) noexcept {
            for (hcpp::u32 i = 0; i < len; ++i) {
                if (s[i] == '\r') continue;
                insert_char(s[i]);
            }
        }

        void load_file(const char* path) noexcept {
            text_len = 0;
            caret = 0;
            scroll_row = 0;
            dirty = false;
            hcpp::u32 got = 0;
            if (hype::vfs::fs_read(path, text_buf, buf_cap - 1, &got) ==
                hype::vfs::FsStatus::Ok) {
                text_len = got;
            }
            str_copy(file_path, path_cap, path);
        }

        void save_file() noexcept {
            hype::vfs::fs_write(file_path, text_buf, text_len);
            dirty = false;
        }

        // ---- rendering --------------------------------------------------

        constexpr hcpp::u32 glyph_w = 8;   // mono advance at 13px fallback
        constexpr hcpp::u32 row_h = 17;

        void paint_editor(hcpp::graphics::Framebuffer& fb,
                          const hype::ui::Rect& box,
                          const hype::ui::Rect& clip) noexcept {
            hype::ui::Canvas canvas(fb);
            canvas.set_clip(clip);
            const hype::ui::Theme& theme = hype::ui::theme_active();
            canvas.fill_rect(box, canvas.color(theme.card));

            if (!mono_face) {
                const hcpp::u32 mono =
                    hype::font::hypefont_face_named("DejaVuSansMono");
                if (mono < hype::font::font_max_faces) {
                    hype::font::hypefont_select(mono);
                    mono_face = true;
                }
            }

            const hcpp::i32 pad = 10;
            const hcpp::u32 rows_visible =
                static_cast<hcpp::u32>(box.h - pad * 2) / row_h;

            // Keep caret row visible.
            const hcpp::u32 caret_row = line_index_of(caret);
            if (caret_row < scroll_row) scroll_row = caret_row;
            if (rows_visible != 0 && caret_row >= scroll_row + rows_visible) {
                scroll_row = caret_row - rows_visible + 1;
            }

            // Status line: path + dirty marker.
            char status[path_cap + 16];
            str_copy(status, sizeof(status), file_path);
            const hcpp::u32 sl = str_len(status);
            if (dirty && sl + 4 < sizeof(status)) {
                status[sl] = ' ';
                status[sl + 1] = '*';
                status[sl + 2] = '\0';
            }
            hype::font::text_draw(fb, box.x + pad, box.y + 2, status,
                                  canvas.color(theme.muted_fg), 10);

            const hcpp::i32 text_y0 = box.y + pad + 12;
            const hcpp::i32 text_x0 = box.x + pad;

            hcpp::u32 pos = pos_of_row(scroll_row);
            for (hcpp::u32 row = 0; row < rows_visible; ++row) {
                if (pos > text_len) break;
                const hcpp::u32 lend = line_end_of(pos);
                const hcpp::u32 len = lend - pos;
                const hcpp::i32 ry = text_y0 +
                    static_cast<hcpp::i32>(row) * row_h;
                // Render the row slice (cap at visible width).
                char rowbuf[160];
                hcpp::u32 rl = len < sizeof(rowbuf) - 1 ? len
                                                        : sizeof(rowbuf) - 1;
                for (hcpp::u32 c = 0; c < rl; ++c) rowbuf[c] = text_buf[pos + c];
                rowbuf[rl] = '\0';
                hype::font::text_draw(fb, text_x0, ry, rowbuf,
                                      canvas.color(theme.fg), 13);
                pos = lend + 1;
            }

            // Caret: inverse-video block at its row/column.
            const hcpp::u32 cr = line_index_of(caret);
            if (cr >= scroll_row && cr < scroll_row + rows_visible) {
                const hcpp::u32 col = caret - line_start_of(caret);
                const hcpp::i32 cx = text_x0 +
                    static_cast<hcpp::i32>(col) * glyph_w;
                const hcpp::i32 cy = text_y0 +
                    static_cast<hcpp::i32>(cr - scroll_row) * row_h;
                canvas.fill_rect(hype::ui::Rect{cx, cy, 2, row_h - 3},
                                 canvas.color(theme.accent));
            }
        }

        // Click-to-position: client coords -> buffer position.
        void position_caret(hcpp::i32 mx, hcpp::i32 my,
                            const hype::ui::Rect& box) noexcept {
            const hcpp::i32 pad = 10;
            const hcpp::i32 rel_y = my - (box.y + pad + 12);
            if (rel_y < 0) return;
            const hcpp::u32 row = scroll_row +
                static_cast<hcpp::u32>(rel_y) / row_h;
            const hcpp::u32 col =
                mx > box.x + pad
                    ? static_cast<hcpp::u32>(mx - box.x - pad) / glyph_w
                    : 0;
            const hcpp::u32 rstart = pos_of_row(row);
            const hcpp::u32 rend = line_end_of(rstart);
            caret = rstart + col < rend ? rstart + col : rend;
        }

        hcpp::i32 hxedit_wndproc(hype::win::XAU xau_win, hcpp::u32 msg,
                                 hcpp::u64 wparam,
                                 hcpp::u64 lparam) noexcept {
            switch (msg) {
                case hype::win::XAU_MSG_CREATE: {
                    if (pending_open[0] != '\0') {
                        load_file(pending_open);
                        pending_open[0] = '\0';
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_PAINT: {
                    const hype::win::XauDC* dc =
                        reinterpret_cast<const hype::win::XauDC*>(lparam);
                    if (dc != nullptr && dc->fb != nullptr &&
                        dc->fb->valid() && !dc->client.empty()) {
                        paint_editor(*dc->fb, dc->client, dc->clip);
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_LBUTTONDOWN: {
                    const hype::win::XauDC* dc = nullptr;
                    (void)dc;
                    // lparam = client coords (y<<16)|x — but positioning
                    // needs the client rect origin; xau keeps it, so use
                    // client-relative coords directly.
                    const hcpp::i32 mx =
                        static_cast<hcpp::i32>(lparam & 0xFFFF);
                    const hcpp::i32 my =
                        static_cast<hcpp::i32>((lparam >> 16) & 0xFFFF);
                    hype::ui::Rect client{};
                    hype::win::xau_client_rect(xau_win, client);
                    // Convert client-relative click into screen coords.
                    position_caret(client.x + mx, client.y + my, client);
                    hype::win::xau_invalidate(xau_win, nullptr);
                    return 0;
                }
                case hype::win::XAU_MSG_CHAR: {
                    const char c = static_cast<char>(wparam & 0xFF);
                    if (c >= 32 || c == '\t') {
                        insert_char(c == '\t' ? ' ' : c);
                        hype::win::xau_invalidate(xau_win, nullptr);
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_KEYDOWN: {
                    const hcpp::u32 scan =
                        static_cast<hcpp::u32>(wparam & 0xFF);
                    const char ascii = static_cast<char>(lparam & 0xFF);
                    bool used = true;
                    switch (scan) {
                        case 0x1C:  // enter
                            insert_char('\n');
                            break;
                        case 0x0E:  // backspace
                            backspace();
                            break;
                        case 0x53:  // delete
                            del_forward();
                            break;
                        case 0x4B:  // left
                            if (caret > 0) --caret;
                            break;
                        case 0x4D:  // right
                            if (caret < text_len) ++caret;
                            break;
                        case 0x48: {  // up
                            const hcpp::u32 ls = line_start_of(caret);
                            if (ls > 0) {
                                const hcpp::u32 col = caret - ls;
                                const hcpp::u32 pls = line_start_of(ls - 1);
                                const hcpp::u32 pend = ls - 1;
                                caret = pls + col < pend ? pls + col : pend;
                            }
                            break;
                        }
                        case 0x50: {  // down
                            const hcpp::u32 le = line_end_of(caret);
                            if (le < text_len) {
                                const hcpp::u32 col =
                                    caret - line_start_of(caret);
                                const hcpp::u32 nls = le + 1;
                                const hcpp::u32 nle = line_end_of(nls);
                                caret = nls + col < nle ? nls + col : nle;
                            }
                            break;
                        }
                        case 0x47:  // home
                            caret = line_start_of(caret);
                            break;
                        case 0x4F:  // end
                            caret = line_end_of(caret);
                            break;
                        case 0x49:  // pageup
                            scroll_row = scroll_row > 20 ? scroll_row - 20 : 0;
                            caret = pos_of_row(scroll_row);
                            break;
                        case 0x51: {  // pagedown
                            const hcpp::u32 rows = total_rows();
                            scroll_row = scroll_row + 20 < rows
                                             ? scroll_row + 20
                                             : (rows > 0 ? rows - 1 : 0);
                            caret = pos_of_row(scroll_row);
                            break;
                        }
                        case 0x1F:  // S — ctrl+s saves (ascii 0x13)
                            if (ascii == 0x13) {
                                save_file();
                            } else {
                                used = false;
                            }
                            break;
                        default:
                            used = false;
                            break;
                    }
                    if (used) {
                        hype::win::xau_invalidate(xau_win, nullptr);
                        return 0;
                    }
                    return hype::win::xau_defproc(xau_win, msg, wparam,
                                                  lparam);
                }
                case hype::win::XAU_MSG_COPY: {
                    hype::ui::clip_set(text_buf, text_len);
                    return 0;
                }
                case hype::win::XAU_MSG_CUT: {
                    hype::ui::clip_set(text_buf, text_len);
                    text_len = 0;
                    caret = 0;
                    dirty = true;
                    hype::win::xau_invalidate(xau_win, nullptr);
                    return 0;
                }
                case hype::win::XAU_MSG_PASTE: {
                    hcpp::u32 len = 0;
                    const char* clip = hype::ui::clip_get(len);
                    if (clip != nullptr && len != 0) {
                        insert_text(clip, len);
                        hype::win::xau_invalidate(xau_win, nullptr);
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_SIZE:
                    hype::win::xau_invalidate(xau_win, nullptr);
                    return 0;
                default:
                    return hype::win::xau_defproc(xau_win, msg, wparam,
                                                  lparam);
            }
        }

        void hxedit_entry(AppCtx& ctx) noexcept {
            if (ctx.fb == nullptr || !ctx.fb->valid() || ctx.region.empty()) {
                return;
            }
            paint_editor(*ctx.fb, ctx.region, ctx.paint_clip());
        }

        void hxedit_close(AppCtx& ctx) noexcept { (void)ctx; }

        const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::User), 0,
            "HxEdit", "HYPEOS://U/apps/HxEdit.hxer",
            hxedit_entry, hxedit_close, nullptr};

    }

    const HxerHeader* hxedit_app() noexcept { return &desc; }

    void hxedit_register_xau() noexcept {
        hype::win::xau_register_class("HxEdit", &hxedit_wndproc, 0, 0);
    }

    // File-association hook: caller sets the path, then opens the app —
    // the CREATE handler loads it.
    void hxedit_open_file(const char* path) noexcept {
        str_copy(pending_open, sizeof(pending_open), path);
    }

}
