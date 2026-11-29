// HxView — image viewer (.hxer user application).
//
// Decodes any codec-registry image (png/jpg/bmp/gif/qoi/tga/tiff/pnm/ico)
// through HypeAICodecsApps into a frame buffer and paints it scaled to
// fit the window (nearest neighbor, aspect-preserving). File association:
// deskicons/hxfiles call hxview_open_file(path) before wm_open("HxView").

#include "kernel/hxrt/apps/builtins.h"

#include "kernel/codecapps/arena.h"
#include "kernel/codecapps/codec.h"
#include "kernel/codecapps/registry.h"
#include "kernel/video/videoframe.h"
#include "kernel/font/hypetext.h"
#include "kernel/ui/canvas.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/theme.h"
#include "kernel/vfs/hypefs.h"
#include "kernel/win/xau.h"

namespace hype::hxrt {

    namespace {

        constexpr hcpp::u32 arena_pages = 900;   // ~3.6 MiB decode arena
        constexpr hcpp::u32 file_cap = 24 * 1024 * 1024;
        constexpr hcpp::u32 path_cap = 96;

        hype::codec::Arena arena;
        bool arena_ready = false;
        hype::codec::FrameBuf frame{};
        bool has_image = false;
        bool decode_failed = false;
        char file_path[path_cap] = {0};
        char pending_open[path_cap] = {0};

        void str_copy(char* dst, hcpp::u32 cap, const char* src) noexcept {
            hcpp::u32 i = 0;
            while (i + 1 < cap && src[i] != '\0') {
                dst[i] = src[i];
                ++i;
            }
            dst[i] = '\0';
        }

        void load_image(const char* path) noexcept {
            has_image = false;
            decode_failed = false;
            frame = hype::codec::FrameBuf{};
            if (!arena_ready) {
                arena_ready = hype::codec::arena_from_pmm(arena, arena_pages);
            }
            if (!arena_ready) {
                decode_failed = true;
                return;
            }
            hype::codec::arena_reset(arena);
            hype::vfs::FsStat info{};
            if (hype::vfs::fs_stat(path, info) != hype::vfs::FsStatus::Ok ||
                info.size == 0 || info.size > file_cap ||
                (info.flags & hype::vfs::FS_DIR) != 0) {
                decode_failed = true;
                return;
            }
            hcpp::u8* raw = static_cast<hcpp::u8*>(
                hype::codec::arena_alloc(arena, info.size, 8));
            if (raw == nullptr) {
                decode_failed = true;
                return;
            }
            hcpp::u32 got = 0;
            if (hype::vfs::fs_read(path, raw, info.size, &got) !=
                    hype::vfs::FsStatus::Ok ||
                got != info.size) {
                decode_failed = true;
                return;
            }
            const hype::codec::CodecId id =
                hype::codec::codec_probe(raw, info.size);
            if (id == hype::codec::CodecId::Unknown) {
                decode_failed = true;
                return;
            }
            if (hype::codec::codec_decode(id, raw, info.size, &frame,
                                          arena) !=
                    hype::codec::CodecStatus::Ok ||
                frame.data == nullptr) {
                decode_failed = true;
                return;
            }
            str_copy(file_path, path_cap, path);
            has_image = true;
        }

        void paint_view(hcpp::graphics::Framebuffer& fb,
                        const hype::ui::Rect& box,
                        const hype::ui::Rect& clip) noexcept {
            hype::ui::Canvas canvas(fb);
            canvas.set_clip(clip);
            const hype::ui::Theme& theme = hype::ui::theme_active();
            canvas.fill_rect(box, canvas.color(theme.bg));

            const hcpp::i32 pad = 8;
            if (!has_image) {
                hype::font::text_draw(
                    fb, box.x + pad, box.y + pad,
                    decode_failed ? "cannot decode image" : "no image",
                    canvas.color(theme.muted_fg), 13);
                return;
            }

            // Aspect-preserving fit into the client area minus padding.
            const hcpp::i32 avail_w = box.w - pad * 2;
            const hcpp::i32 avail_h = box.h - pad * 2;
            if (avail_w <= 0 || avail_h <= 0) return;
            hcpp::u32 scale_q16 = 0;  // dst = src * scale (downscale only)
            const hcpp::u64 sw = frame.width;
            const hcpp::u64 sh = frame.height;
            hcpp::u64 sx = (static_cast<hcpp::u64>(avail_w) << 16) / sw;
            hcpp::u64 sy = (static_cast<hcpp::u64>(avail_h) << 16) / sh;
            hcpp::u64 sfit = sx < sy ? sx : sy;
            if (sfit > 0x10000) sfit = 0x10000;  // never upscale
            scale_q16 = static_cast<hcpp::u32>(sfit);
            const hcpp::u32 dw =
                static_cast<hcpp::u32>((sw * scale_q16) >> 16);
            const hcpp::u32 dh =
                static_cast<hcpp::u32>((sh * scale_q16) >> 16);
            if (dw == 0 || dh == 0) return;
            const hcpp::i32 ox = box.x + pad + (avail_w - static_cast<hcpp::i32>(dw)) / 2;
            const hcpp::i32 oy = box.y + pad + (avail_h - static_cast<hcpp::i32>(dh)) / 2;

            const hcpp::u32 bpp =
                frame.format == hype::video::PixelFormat::RGB32 ? 4 : 3;
            const hcpp::u32 pitch = frame.pitch >= frame.width * bpp
                                        ? frame.pitch
                                        : frame.width * bpp;
            for (hcpp::u32 y = 0; y < dh; ++y) {
                const hcpp::u32 sy2 =
                    static_cast<hcpp::u32>((static_cast<hcpp::u64>(y) << 16) /
                                           scale_q16);
                if (sy2 >= frame.height) break;
                const hcpp::u8* row = frame.data +
                    static_cast<hcpp::size_t>(sy2) * pitch;
                const hcpp::i32 dy = oy + static_cast<hcpp::i32>(y);
                if (dy < clip.y || dy >= clip.bottom()) continue;
                for (hcpp::u32 x = 0; x < dw; ++x) {
                    const hcpp::u32 sx2 =
                        static_cast<hcpp::u32>((static_cast<hcpp::u64>(x) << 16) /
                                               scale_q16);
                    if (sx2 >= frame.width) break;
                    const hcpp::u8* px = row + sx2 * bpp;
                    const hcpp::i32 dx = ox + static_cast<hcpp::i32>(x);
                    if (dx < clip.x || dx >= clip.right()) continue;
                    fb.put_pixel(static_cast<hcpp::u32>(dx),
                                 static_cast<hcpp::u32>(dy),
                                 fb.encode_rgb(px[0], px[1], px[2]));
                }
            }

            // Status strip: dimensions + path leaf.
            char status[128];
            hcpp::u32 n = 0;
            const char* leaf = file_path;
            for (hcpp::u32 i = 0; file_path[i] != '\0'; ++i) {
                if (file_path[i] == '/') leaf = file_path + i + 1;
            }
            while (leaf[n] != '\0' && n + 40 < sizeof(status)) {
                status[n] = leaf[n];
                ++n;
            }
            status[n] = '\0';
            char dims[40];
            hcpp::u32 dn = 0;
            dims[dn++] = ' ';
            // width x height decimal
            char num[12];
            hcpp::u32 v = frame.width;
            hcpp::u32 nd = 0;
            do { num[nd++] = static_cast<char>('0' + v % 10); v /= 10; } while (v != 0);
            while (nd != 0) dims[dn++] = num[--nd];
            dims[dn++] = 'x';
            v = frame.height;
            nd = 0;
            do { num[nd++] = static_cast<char>('0' + v % 10); v /= 10; } while (v != 0);
            while (nd != 0) dims[dn++] = num[--nd];
            dims[dn] = '\0';
            for (hcpp::u32 i = 0; dims[i] != '\0' && n + 1 < sizeof(status); ++i) {
                status[n++] = dims[i];
            }
            status[n] = '\0';
            hype::font::text_draw(fb, box.x + pad, box.bottom() - 16, status,
                                  canvas.color(theme.muted_fg), 10);
        }

        hcpp::i32 hxview_wndproc(hype::win::XAU xau_win, hcpp::u32 msg,
                                 hcpp::u64 wparam,
                                 hcpp::u64 lparam) noexcept {
            switch (msg) {
                case hype::win::XAU_MSG_CREATE: {
                    if (pending_open[0] != '\0') {
                        load_image(pending_open);
                        pending_open[0] = '\0';
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_PAINT: {
                    const hype::win::XauDC* dc =
                        reinterpret_cast<const hype::win::XauDC*>(lparam);
                    if (dc != nullptr && dc->fb != nullptr &&
                        dc->fb->valid() && !dc->client.empty()) {
                        paint_view(*dc->fb, dc->client, dc->clip);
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

        void hxview_entry(AppCtx& ctx) noexcept {
            if (ctx.fb == nullptr || !ctx.fb->valid() || ctx.region.empty()) {
                return;
            }
            paint_view(*ctx.fb, ctx.region, ctx.paint_clip());
        }

        void hxview_close(AppCtx& ctx) noexcept { (void)ctx; }

        const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::User), 0,
            "HxView", "HYPEOS://U/apps/HxView.hxer",
            hxview_entry, hxview_close, nullptr};

    }

    const HxerHeader* hxview_app() noexcept { return &desc; }

    void hxview_register_xau() noexcept {
        hype::win::xau_register_class("HxView", &hxview_wndproc, 0, 0);
    }

    void hxview_open_file(const char* path) noexcept {
        str_copy(pending_open, sizeof(pending_open), path);
    }

}
