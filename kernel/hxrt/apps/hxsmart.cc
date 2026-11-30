#include "kernel/hxrt/apps/builtins.h"

#include "hcpp/ml/infer.hpp"
#include "kernel/ui/canvas.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/theme.h"
#include "kernel/win/xau.h"

// HxSmart — first real consumer of the hcpp/ml inference engine.
// embeds a hand-built .hxm model: a 2-layer dense network 4->4->2
// scoring bluetooth audio configurations (bitpool/subbands/blocks/
// rate normalized to 0..1) into stereo-quality classes. weights are
// fixed documented values — no training pipeline in v1, the point is
// proving the inference path inside a real application surface.

namespace hype::hxrt {
    namespace {

        // .hxm layout (infer_load format facts): 'HXML' ver(1) layers(1)
        // then per layer 12 bytes: in_dim(2) out_dim(2) activation(1)
        // woff(4) + padding to 12 hmm — actual descriptor is 12 bytes:
        // in(2) out(2) act(1) woff(4) + 3 pad. weights blob follows as
        // little-endian f32 row-major [out][in] per matvec layout.
        //
        // model: layer0 dense 4->4 relu, layer1 dense 4->2 softmax.
        // weights chosen so class0 = "low quality", class1 = "high
        // quality": high bitpool/subbands push class1 up.
        float g_score[2] = {};
        bool g_ran = false;
        char g_line[96] = {};

        void f32le(hcpp::u8* p, float f) noexcept {
            union { float f; hcpp::u8 b[4]; } u;
            u.f = f;
            for (int i = 0; i < 4; ++i) p[i] = u.b[i];
        }

        // build the model blob into a static buffer once — documented
        // weights, no payload file dependency in v1
        hcpp::size_t build_model(hcpp::u8* out, hcpp::size_t cap) noexcept {
            if (cap < 256) return 0;
            hcpp::size_t pos = 0;
            out[pos++] = 'H'; out[pos++] = 'X';
            out[pos++] = 'M'; out[pos++] = 'L';
            out[pos++] = 1;   // version
            out[pos++] = 2;   // layers
            // descriptor size is 12 bytes per layer header — the loader
            // reads in(2) out(2) act(1) woff(4) from the first 9
            const hcpp::size_t desc0 = pos;
            pos += 12 * 2;
            const hcpp::size_t w0 = pos;      // layer0 weights 4x4 = 16 floats
            pos += 16 * 4;
            const hcpp::size_t w1 = pos;      // layer1 weights 2x4 = 8 floats
            pos += 8 * 4;
            // layer0: 4->4, relu (activation 1), weights at w0
            hcpp::u8* d = out + desc0;
            d[0] = 4; d[1] = 0; d[2] = 4; d[3] = 0; d[4] = 1;
            d[5] = static_cast<hcpp::u8>(w0 & 0xFF);
            d[6] = static_cast<hcpp::u8>((w0 >> 8) & 0xFF);
            d[7] = static_cast<hcpp::u8>((w0 >> 16) & 0xFF);
            d[8] = static_cast<hcpp::u8>((w0 >> 24) & 0xFF);
            d += 12;
            d[0] = 4; d[1] = 0; d[2] = 2; d[3] = 0; d[4] = 2;  // softmax
            d[5] = static_cast<hcpp::u8>(w1 & 0xFF);
            d[6] = static_cast<hcpp::u8>((w1 >> 8) & 0xFF);
            d[7] = static_cast<hcpp::u8>((w1 >> 16) & 0xFF);
            d[8] = static_cast<hcpp::u8>((w1 >> 24) & 0xFF);
            // layer0 weights: row-major out x in. row r emphasises
            // input r so each hidden unit tracks one feature.
            static const float idw[16] = {
                1.5f, 0.1f, 0.1f, 0.0f,
                0.1f, 1.5f, 0.1f, 0.0f,
                0.1f, 0.1f, 1.5f, 0.0f,
                0.1f, 0.1f, 0.1f, 1.2f,
            };
            for (int i = 0; i < 16; ++i) f32le(out + w0 + i * 4, idw[i]);
            // layer1: class0 low, class1 high — positive weights on all
            // quality features for class1, negative for class0.
            static const float outw[8] = {
                -1.0f, -1.0f, -0.8f, -0.5f,
                 1.2f,  1.0f,  0.9f,  0.6f,
            };
            for (int i = 0; i < 8; ++i) f32le(out + w1 + i * 4, outw[i]);
            return pos;
        }

        void run_inference() noexcept {
            static hcpp::u8 blob[256];
            const hcpp::size_t len = build_model(blob, sizeof(blob));
            hcpp::ml::InferModel model{};
            if (len == 0 || !hcpp::ml::infer_load(blob, len, model)) {
                g_score[0] = g_score[1] = 0;
                g_ran = false;
                return;
            }
            // input: a2dp high-quality config normalized —
            // bitpool 53/64, subbands 8/8, blocks 16/16, rate 44.1/48
            const float input[4] = {0.83f, 1.0f, 1.0f, 0.92f};
            float sa[8] = {}, sb[8] = {};
            g_ran = hcpp::ml::infer_run(model, input, g_score, sa, sb, 8);
            // format result line once
            hcpp::u32 n = 0;
            const char* pre = "hq-config class: ";
            for (hcpp::u32 i = 0; pre[i] != '\0'; ++i) g_line[n++] = pre[i];
            const int winner = g_score[1] > g_score[0] ? 1 : 0;
            g_line[n++] = winner ? '1' : '0';
            const char* tail = winner ? " (high quality)" : " (low quality)";
            for (hcpp::u32 i = 0; tail[i] != '\0'; ++i) g_line[n++] = tail[i];
            g_line[n] = '\0';
        }

        void paint_smart(hcpp::graphics::Framebuffer& fb,
                         const hype::ui::Rect& box,
                         const hype::ui::Rect& clip) noexcept {
            hype::ui::Canvas canvas(fb);
            canvas.set_clip(clip);
            const hype::ui::Theme& theme = hype::ui::theme_active();
            hype::ui::rui_panel(canvas, box, hype::ui::rui_elev_window);
            const hcpp::i32 x = box.x + 20;
            hcpp::i32 y = box.y + 36;
            canvas.draw_text(x, y, "HxSmart - ml inference", canvas.color(theme.accent));
            y += 24;
            if (!g_ran) run_inference();
            canvas.draw_text(x, y, g_ran ? g_line : "model load failed",
                             canvas.color(theme.fg));
            y += 22;
            // score bars: class0 / class1 softmax outputs
            for (int c = 0; c < 2; ++c) {
                canvas.draw_text(x, y, c == 0 ? "low " : "high",
                                 canvas.color(theme.muted_fg));
                const hcpp::i32 bw = static_cast<hcpp::i32>(g_score[c] * 200.0f);
                const hype::ui::Rect bar{x + 48, y + 2, bw < 1 ? 1 : bw, 12};
                canvas.fill_rect(bar, canvas.color(
                    c == 1 ? theme.accent : theme.border_strong));
                y += 20;
            }
        }

        hcpp::i32 hxsmart_wndproc(hype::win::XAU xau_win, hcpp::u32 msg,
                                  hcpp::u64 wparam,
                                  hcpp::u64 lparam) noexcept {
            switch (msg) {
                case hype::win::XAU_MSG_PAINT: {
                    const hype::win::XauDC* dc =
                        reinterpret_cast<const hype::win::XauDC*>(lparam);
                    if (dc != nullptr && dc->fb != nullptr &&
                        dc->fb->valid() && !dc->client.empty()) {
                        paint_smart(*dc->fb, dc->client, dc->clip);
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_LBUTTONDOWN:
                    g_ran = false;  // re-run on click
                    hype::win::xau_invalidate(xau_win, nullptr);
                    return 0;
                default:
                    return hype::win::xau_defproc(xau_win, msg, wparam,
                                                  lparam);
            }
        }

        void hxsmart_entry(AppCtx& ctx) noexcept {
            if (ctx.fb == nullptr || !ctx.fb->valid() || ctx.region.empty())
                return;
            paint_smart(*ctx.fb, ctx.region, ctx.paint_clip());
        }

        void hxsmart_close(AppCtx& ctx) noexcept { (void)ctx; }

        const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "HxSmart", "HYPEOS://S/apps/HxSmart.hxersys",
            hxsmart_entry, hxsmart_close, nullptr};
    }

    const HxerHeader* hxsmart_app() noexcept { return &desc; }

    void hxsmart_register_xau() noexcept {
        hype::win::xau_register_class("HxSmart", &hxsmart_wndproc, 0, 0);
    }
}
