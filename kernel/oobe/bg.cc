#include "bg.h"

extern "C" void oobe_asm_hspan_blend(hcpp::u32* dst, hcpp::u64 count,
                                     hcpp::u32 color, hcpp::u32 alpha);
extern "C" void oobe_asm_copy_span(hcpp::u8* dst, hcpp::u8* src, hcpp::u64 bytes);

#include "kernel/memory/heap.h"
#include "kernel/sched/watchdog.h"

namespace hype::oobe::bg {
namespace {

    hcpp::u32 lcg(hcpp::u32& s) noexcept {
        s = s * 1664525u + 1013904223u;
        return s >> 8;
    }

    // dark-blue circuit palette — glow colors pre-blended toward black
    constexpr hcpp::u32 CORE  = 0x3A70FF;  // hot trace core
    constexpr hcpp::u32 MID   = 0x16295E;  // inner bloom
    constexpr hcpp::u32 OUTER = 0x0A1230;  // outer bloom
    constexpr hcpp::u32 EDGE  = 0x24468F;  // chip outlines
    constexpr hcpp::u32 FILL  = 0x04050C;  // chip bodies
    constexpr hcpp::u32 DOT   = 0x4A80FF;  // vias / dotted rows
    constexpr hcpp::u32 BASE  = 0x020208;  // substrate

    // board plane rotated ~30 degrees — fixed point cos/sin in 1/256
    constexpr hcpp::i32 COS = 222;   // cos(30°) * 256
    constexpr hcpp::i32 SIN = 128;   // sin(30°) * 256

    inline void rot(hcpp::i32 x, hcpp::i32 y, hcpp::i32 cx, hcpp::i32 cy,
                    hcpp::i32& rx, hcpp::i32& ry) noexcept {
        const hcpp::i32 dx = x - cx;
        const hcpp::i32 dy = y - cy;
        rx = cx + (dx * COS - dy * SIN) / 256;
        ry = cy + (dx * SIN + dy * COS) / 256;
    }

    void rline(ui::Canvas& canvas, hcpp::i32 x0, hcpp::i32 y0, hcpp::i32 x1,
               hcpp::i32 y1, hcpp::i32 cx, hcpp::i32 cy, hcpp::u32 rgb) noexcept {
        hcpp::i32 ax, ay, bx, by;
        rot(x0, y0, cx, cy, ax, ay);
        rot(x1, y1, cx, cy, bx, by);
        canvas.draw_line(ax, ay, bx, by, canvas.color(rgb));
    }

    void hspan(hcpp::graphics::Framebuffer& fb, hcpp::i32 x, hcpp::i32 y,
               hcpp::i32 len, hcpp::u32 color, hcpp::u32 alpha) noexcept {
        if (y < 0 || y >= static_cast<hcpp::i32>(fb.height()) || len <= 0) return;
        if (x < 0) { len += x; x = 0; }
        const hcpp::i32 w = static_cast<hcpp::i32>(fb.width());
        if (x + len > w) len = w - x;
        if (len <= 0) return;
        volatile hcpp::u8* base = fb.base() + static_cast<hcpp::u64>(y) * fb.pitch() +
                                  static_cast<hcpp::u64>(x) * 4;
        oobe_asm_hspan_blend(reinterpret_cast<hcpp::u32*>(const_cast<hcpp::u8*>(base)),
                             static_cast<hcpp::u64>(len), color, alpha);
    }

}  // namespace

    void render_static(ui::Canvas& canvas, const ui::Rect& screen) noexcept {
        canvas.fill_rect(screen, canvas.color(BASE));
        const hcpp::i32 cx = screen.w / 2;
        const hcpp::i32 cy = screen.h / 2;
        // board space is oversized so rotation never exposes bare corners
        const hcpp::i32 bw = screen.w * 3 / 2;
        const hcpp::i32 bh = screen.h * 3 / 2;
        const hcpp::i32 bx0 = cx - bw / 2;
        const hcpp::i32 by0 = cy - bh / 2;

        // ---- dense horizontal trace network with bloom ----
        const hcpp::i32 pitch = 22;
        hcpp::u32 pet_ctr = 0;
        for (hcpp::i32 y = by0; y < by0 + bh; y += pitch) {
            if ((++pet_ctr & 7u) == 0u) hype::wdt::wdt_pet_name("input");
            hcpp::u32 lseed = 0x7ACE0000u + static_cast<hcpp::u32>(y) * 977u;
            hcpp::i32 x = bx0 - static_cast<hcpp::i32>(lcg(lseed) % 90);
            while (x < bx0 + bw) {
                const hcpp::i32 len = 90 + static_cast<hcpp::i32>(lcg(lseed) % 300);
                if ((lcg(lseed) & 3u) != 0) {
                    rline(canvas, x, y, x + len, y, cx, cy, CORE);
                    rline(canvas, x, y - 2, x + len, y - 2, cx, cy, MID);
                    rline(canvas, x, y + 2, x + len, y + 2, cx, cy, MID);
                    rline(canvas, x, y - 4, x + len, y - 4, cx, cy, OUTER);
                    rline(canvas, x, y + 4, x + len, y + 4, cx, cy, OUTER);
                }
                x += len + 30 + static_cast<hcpp::i32>(lcg(lseed) % 110);
            }
        }

        // ---- vertical jumpers ----
        hcpp::u32 vseed = 0xBEEF01u;
        for (hcpp::u32 v = 0; v < 26; ++v) {
            const hcpp::i32 jx = bx0 + static_cast<hcpp::i32>(lcg(vseed) %
                                 static_cast<hcpp::u32>(bw));
            const hcpp::i32 jy = by0 + static_cast<hcpp::i32>(lcg(vseed) %
                                 static_cast<hcpp::u32>(bh - 120));
            const hcpp::i32 jl = 40 + static_cast<hcpp::i32>(lcg(vseed) % 80);
            rline(canvas, jx, jy, jx, jy + jl, cx, cy, CORE);
            rline(canvas, jx - 2, jy, jx - 2, jy + jl, cx, cy, MID);
            rline(canvas, jx + 2, jy, jx + 2, jy + jl, cx, cy, MID);
        }

        // ---- dotted parallel rows — the reference's signature texture ----
        hcpp::u32 dseed = 0xD0705u;
        for (hcpp::u32 r = 0; r < 14; ++r) {
            const hcpp::i32 dy = by0 + static_cast<hcpp::i32>(lcg(dseed) %
                                 static_cast<hcpp::u32>(bh));
            const hcpp::i32 dx0 = bx0 + static_cast<hcpp::i32>(lcg(dseed) %
                                  static_cast<hcpp::u32>(bw / 2));
            const hcpp::i32 dlen = 160 + static_cast<hcpp::i32>(lcg(dseed) % 260);
            const bool vert = (lcg(dseed) & 1u) != 0;
            for (hcpp::i32 d = 0; d < dlen; d += 7) {
                for (hcpp::i32 par = 0; par < 3; ++par) {
                    hcpp::i32 px = vert ? dx0 + par * 9 : dx0 + d;
                    hcpp::i32 py = vert ? dy + d : dy + par * 9;
                    hcpp::i32 rx, ry;
                    rot(px, py, cx, cy, rx, ry);
                    canvas.fill_rect(ui::Rect{rx, ry, 2, 2}, canvas.color(DOT));
                }
            }
        }

        // ---- dark chip blocks, rotated with the board ----
        hcpp::u32 cseed = 0xC1CCu;
        for (hcpp::u32 c = 0; c < 22; ++c) {
            hype::wdt::wdt_pet_name("input");
            const hcpp::i32 cw = 70 + static_cast<hcpp::i32>(lcg(cseed) % 190);
            const hcpp::i32 ch = 30 + static_cast<hcpp::i32>(lcg(cseed) % 90);
            const hcpp::i32 cxp = bx0 + static_cast<hcpp::i32>(lcg(cseed) %
                                  static_cast<hcpp::u32>(bw - cw));
            const hcpp::i32 cyp = by0 + static_cast<hcpp::i32>(lcg(cseed) %
                                  static_cast<hcpp::u32>(bh - ch));
            // body: rows in board space, each drawn as a rotated line
            for (hcpp::i32 row = 0; row < ch; row += 2) {
                rline(canvas, cxp, cyp + row, cxp + cw, cyp + row, cx, cy, FILL);
                rline(canvas, cxp, cyp + row + 1, cxp + cw, cyp + row + 1, cx, cy, FILL);
            }
            // glowing outline
            rline(canvas, cxp, cyp, cxp + cw, cyp, cx, cy, EDGE);
            rline(canvas, cxp, cyp + ch, cxp + cw, cyp + ch, cx, cy, EDGE);
            rline(canvas, cxp, cyp, cxp, cyp + ch, cx, cy, EDGE);
            rline(canvas, cxp + cw, cyp, cxp + cw, cyp + ch, cx, cy, EDGE);
        }

    }

    static bool force_copy = false;
    void bg_invalidate() noexcept { force_copy = true; }

    void blit_cache(ui::Canvas& canvas, const ui::Rect& screen) noexcept {
        bg_invalidate();
        paint_circuit(canvas, screen, 0);
    }

    void paint_circuit(ui::Canvas& canvas, const ui::Rect& screen,
                       hcpp::u32 anim_tick) noexcept {
        hcpp::graphics::Framebuffer& fb = canvas.target();
        // low-res board cache (1/3 scale) — rotation-heavy render is
        // one-time, and the upscale softens edges like real bloom
        constexpr hcpp::u32 SCALE = 3;
        static hcpp::u8* cache = nullptr;
        static hcpp::u32 lw = 0, lh = 0;
        static bool copied = false;
        if (force_copy) copied = false;
        const bool tight = fb.pitch() == fb.width() * 4;
        if (!copied && tight) {
            const hcpp::u32 nw = fb.width() / SCALE;
            const hcpp::u32 nh = fb.height() / SCALE;
            if (cache == nullptr || lw != nw || lh != nh) {
                if (cache == nullptr) {
                    cache = static_cast<hcpp::u8*>(
                        memory::heap_alloc(nw * nh * 4 + 64));
                }
                if (cache != nullptr) {
                    lw = nw;
                    lh = nh;
                    // correct small geometry — with_base would keep the
                    // full-size pitch and corrupt the heap past the cache
                    hcpp::graphics::Framebuffer cfb(cache, lw, lh, lw * 4,
                                                    32, 8, 16, 8, 8, 8, 0);
                    ui::Canvas cc(cfb);
                    render_static(cc, ui::Rect{0, 0,
                        static_cast<hcpp::i32>(lw),
                        static_cast<hcpp::i32>(lh)});
                }
            }
            if (cache != nullptr) {
                // upscale rows: each fb row copies its src row's pixels x3
                for (hcpp::u32 row = 0; row < fb.height(); ++row) {
                    if ((row & 31u) == 0u) hype::wdt::wdt_pet_name("input");
                    const hcpp::u32 srow = row / SCALE;
                    const hcpp::u32* src = reinterpret_cast<const hcpp::u32*>(
                        cache + static_cast<hcpp::u64>(srow) * lw * 4);
                    hcpp::u32* dst = reinterpret_cast<hcpp::u32*>(
                        const_cast<hcpp::u8*>(fb.base() +
                            static_cast<hcpp::u64>(row) * fb.pitch()));
                    hcpp::u32 x = 0;
                    for (hcpp::u32 sx = 0; sx < lw && x + SCALE <= fb.width();
                         ++sx) {
                        const hcpp::u32 px = src[sx];
                        dst[x] = px;
                        dst[x + 1] = px;
                        dst[x + 2] = px;
                        x += SCALE;
                    }
                }
                // scanlines baked straight into the framebuffer — once
                for (hcpp::i32 sy = 0; sy < screen.h; sy += 4)
                    hspan(fb, 0, sy, screen.w, 0x000000, 30);
            }
            copied = true;
            force_copy = false;
        } else if (!tight) {
            canvas.fill_rect(screen, canvas.color(BASE));
        }
        // restore previous pulse cells — redraw the small patch through
        // the same upscale so erased pixels match the board exactly
        static hcpp::i32 prev_x[5] = {-1, -1, -1, -1, -1};
        static hcpp::i32 prev_y[5] = {0, 0, 0, 0, 0};
        if (cache != nullptr && tight && copied) {
            for (hcpp::u32 p = 0; p < 5; ++p) {
                if (prev_x[p] < 0) continue;
                for (hcpp::i32 ry = prev_y[p] - 6; ry <= prev_y[p] + 6; ++ry) {
                    if (ry < 0 || ry >= screen.h) continue;
                    const hcpp::u32 srow = static_cast<hcpp::u32>(ry) / SCALE;
                    if (srow >= lh) continue;
                    const hcpp::u32* src = reinterpret_cast<const hcpp::u32*>(
                        cache + static_cast<hcpp::u64>(srow) * lw * 4);
                    hcpp::u32* dst = reinterpret_cast<hcpp::u32*>(
                        const_cast<hcpp::u8*>(fb.base() +
                            static_cast<hcpp::u64>(ry) * fb.pitch()));
                    hcpp::i32 rx0 = prev_x[p] - 48;
                    if (rx0 < 0) rx0 = 0;
                    hcpp::i32 rx1 = prev_x[p] + 12;
                    if (rx1 > screen.w) rx1 = screen.w;
                    for (hcpp::i32 xx = rx0; xx + 2 < rx1; xx += 3) {
                        const hcpp::u32 sx = static_cast<hcpp::u32>(xx) / SCALE;
                        if (sx >= lw) break;
                        const hcpp::u32 px = src[sx];
                        dst[xx] = px;
                        dst[xx + 1] = px;
                        dst[xx + 2] = px;
                    }
                }
            }
        }
        const hcpp::i32 cx = screen.w / 2;
        const hcpp::i32 cy = screen.h / 2;
        const hcpp::i32 bw = screen.w * 3 / 2;
        const hcpp::i32 bh = screen.h * 3 / 2;
        const hcpp::i32 bx0 = cx - bw / 2;
        const hcpp::i32 by0 = cy - bh / 2;
        const hcpp::i32 pitch = 22;
        // pulses — the only per-frame animated layer
        for (hcpp::u32 p = 0; p < 5; ++p) {
            const hcpp::i32 lane = by0 + pitch * (2 + static_cast<hcpp::i32>(p) * 5);
            const hcpp::i32 speed = 4 + static_cast<hcpp::i32>(p % 3);
            const hcpp::i32 span = bw + 120;
            const hcpp::i32 lx = bx0 + ((static_cast<hcpp::i32>(anim_tick) * speed +
                                   static_cast<hcpp::i32>(p) * 311) % span) - 60;
            hcpp::i32 rx, ry;
            rot(lx, lane, cx, cy, rx, ry);
            prev_x[p] = rx;
            prev_y[p] = ry;
            canvas.fill_rect(ui::Rect{rx - 1, ry - 1, 4, 4}, canvas.color(0xA0C0FF));
            for (hcpp::i32 t = 1; t <= 4; ++t) {
                hcpp::i32 tx, ty;
                rot(lx - t * 8, lane, cx, cy, tx, ty);
                canvas.fill_rect(ui::Rect{tx, ty, 2, 2},
                                 canvas.color(t < 3 ? CORE : MID));
            }
        }
    }

}  // namespace hype::oobe::bg
