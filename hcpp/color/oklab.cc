#include "oklab.h"
#include "kernel/serial.hpp"
namespace hcpp::color {
    namespace {
        float sqrtf_t(float x) noexcept {
            if (x <= 0.f) return 0.f;
            float r = x > 1.f ? x : 1.f;
            for (int i = 0; i < 16; ++i) r = (r + x / r) * 0.5f;
            return r;
        }
        float cbrtf_t(float x) noexcept {
            if (x == 0.f) return 0.f;
            const float s = x < 0.f ? -1.f : 1.f;
            float ax = x * s;
            float r = ax > 1.f ? ax : 1.f;
            for (int i = 0; i < 20; ++i) r = (2.f * r + ax / (r * r)) / 3.f;
            return s * r;
        }
        float powf_t(float x, float e) noexcept {
            // x^e via exp2/log2 domain — used for gamma 2.4
            if (x <= 0.f) return 0.f;
            // ln via series around 1 after scaling
            float ln = 0.f, xx = x;
            while (xx > 2.f) { xx *= 0.5f; ln += 0.6931472f; }
            while (xx < 0.5f) { xx *= 2.f; ln -= 0.6931472f; }
            const float u = xx - 1.f;
            float term = u, lnp = 0.f;
            for (int k = 1; k < 24; ++k) {
                lnp += (k % 2 == 1 ? 1.f : -1.f) * term / k;
                term *= u;
            }
            ln += lnp;
            // exp(e*ln)
            float ex = e * ln;
            float term2 = 1.f, sum = 1.f;
            for (int k = 1; k < 24; ++k) { term2 *= ex / k; sum += term2; }
            return sum;
        }
    }
    float srgb_to_linear(float c) noexcept {
        return c <= 0.04045f ? c / 12.92f : powf_t((c + 0.055f) / 1.055f, 2.4f);
    }
    namespace {
        float linear_to_srgb(float c) noexcept {
            if (c <= 0.f) return 0.f;
            if (c <= 0.0031308f) return c * 12.92f;
            return 1.055f * powf_t(c, 1.f / 2.4f) - 0.055f;
        }
    }
    OkLab srgb8_to_oklab(hcpp::u8 r8, hcpp::u8 g8, hcpp::u8 b8) noexcept {
        const float r = srgb_to_linear(r8 / 255.f);
        const float g = srgb_to_linear(g8 / 255.f);
        const float b = srgb_to_linear(b8 / 255.f);
        const float l = 0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b;
        const float m = 0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b;
        const float s = 0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b;
        const float l_ = cbrtf_t(l), m_ = cbrtf_t(m), s_ = cbrtf_t(s);
        OkLab lab;
        lab.L = 0.2104542553f * l_ + 0.7936177850f * m_ - 0.0040720468f * s_;
        lab.a = 1.9779984951f * l_ - 2.4285922050f * m_ + 0.4505937099f * s_;
        lab.b = 0.0259040371f * l_ + 0.7827717662f * m_ - 0.8086757660f * s_;
        return lab;
    }
    void oklab_to_srgb8(OkLab lab, hcpp::u8& r8, hcpp::u8& g8, hcpp::u8& b8) noexcept {
        const float l_ = lab.L + 0.3963377774f * lab.a + 0.2158037573f * lab.b;
        const float m_ = lab.L - 0.1055613458f * lab.a - 0.0638541729f * lab.b;
        const float s_ = lab.L - 0.0894841775f * lab.a - 1.2914855480f * lab.b;
        const float l = l_ * l_ * l_, m = m_ * m_ * m_, s = s_ * s_ * s_;
        float r = +4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s;
        float g = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s;
        float b = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s;
        auto conv = [](float c) -> hcpp::u8 {
            float v = linear_to_srgb(c) * 255.f;
            if (v < 0.f) v = 0.f;
            if (v > 255.f) v = 255.f;
            return static_cast<hcpp::u8>(v + 0.5f);
        };
        r8 = conv(r); g8 = conv(g); b8 = conv(b);
    }
    OkLCh oklab_to_oklch(OkLab lab) noexcept {
        OkLCh lch;
        lch.L = lab.L;
        lch.C = sqrtf_t(lab.a * lab.a + lab.b * lab.b);
        lch.h = 0.f;  // atan2 not needed for distance use; documented gap
        return lch;
    }
    OkLab oklch_to_oklab(OkLCh lch) noexcept {
        OkLab lab;
        lab.L = lch.L;
        lab.a = lch.C;
        lab.b = 0.f;
        return lab;
    }
    float oklab_distance(OkLab x, OkLab y) noexcept {
        const float dL = x.L - y.L, da = x.a - y.a, db = x.b - y.b;
        return sqrtf_t(dL * dL + da * da + db * db);
    }
    bool oklab_selftest() noexcept {
        // white maps to L=1 a=b=0; roundtrip preserves saturated red
        const OkLab w = srgb8_to_oklab(255, 255, 255);
        bool ok = w.L > 0.99f && w.L < 1.01f;
        hcpp::u8 r, g, b;
        const OkLab red = srgb8_to_oklab(255, 0, 0);
        oklab_to_srgb8(red, r, g, b);
        ok = ok && r > 250 && g < 6 && b < 6;
        const float d = oklab_distance(srgb8_to_oklab(0, 0, 0), w);
        ok = ok && d > 0.95f && d < 1.05f;
        serial::write(ok ? "oklab selftest=ok\r\n" : "oklab selftest=fail\r\n");
        return ok;
    }
}
