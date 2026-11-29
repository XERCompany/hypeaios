#include "cv.h"
#include "kernel/serial.hpp"
namespace hcpp::cv {
    void grayscale(const hcpp::u8* rgba, hcpp::u8* gray, hcpp::u32 w, hcpp::u32 h) noexcept {
        for (hcpp::u32 i = 0; i < w * h; ++i) {
            const hcpp::u32 r = rgba[i * 4], g = rgba[i * 4 + 1], b = rgba[i * 4 + 2];
            gray[i] = static_cast<hcpp::u8>((r * 77 + g * 150 + b * 29) >> 8);
        }
    }
    void gaussian_blur(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8* tmp) noexcept {
        // separable 5-tap kernel [1 4 6 4 1]/16, horizontal then vertical
        for (hcpp::u32 y = 0; y < h; ++y)
            for (hcpp::u32 x = 0; x < w; ++x) {
                hcpp::u32 acc = 0;
                for (int k = -2; k <= 2; ++k) {
                    hcpp::i32 xx = static_cast<hcpp::i32>(x) + k;
                    if (xx < 0) xx = 0;
                    if (xx >= static_cast<hcpp::i32>(w)) xx = w - 1;
                    const hcpp::u32 kv = k == 0 ? 6 : (k == -1 || k == 1 ? 4 : 1);
                    acc += img[y * w + xx] * kv;
                }
                tmp[y * w + x] = static_cast<hcpp::u8>(acc >> 4);
            }
        for (hcpp::u32 y = 0; y < h; ++y)
            for (hcpp::u32 x = 0; x < w; ++x) {
                hcpp::u32 acc = 0;
                for (int k = -2; k <= 2; ++k) {
                    hcpp::i32 yy = static_cast<hcpp::i32>(y) + k;
                    if (yy < 0) yy = 0;
                    if (yy >= static_cast<hcpp::i32>(h)) yy = h - 1;
                    const hcpp::u32 kv = k == 0 ? 6 : (k == -1 || k == 1 ? 4 : 1);
                    acc += tmp[yy * w + x] * kv;
                }
                img[y * w + x] = static_cast<hcpp::u8>(acc >> 4);
            }
    }
    void median3(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8* tmp) noexcept {
        for (hcpp::u32 y = 0; y < h; ++y)
            for (hcpp::u32 x = 0; x < w; ++x) {
                hcpp::u8 v[9]; int n = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        hcpp::i32 yy = y + dy, xx = x + dx;
                        if (yy >= 0 && yy < static_cast<hcpp::i32>(h) && xx >= 0 && xx < static_cast<hcpp::i32>(w))
                            v[n++] = img[yy * w + xx];
                    }
                for (int i = 0; i < n; ++i)
                    for (int j = i + 1; j < n; ++j)
                        if (v[j] < v[i]) { hcpp::u8 t = v[i]; v[i] = v[j]; v[j] = t; }
                tmp[y * w + x] = v[n / 2];
            }
        for (hcpp::u32 i = 0; i < w * h; ++i) img[i] = tmp[i];
    }
    void sobel(const hcpp::u8* img, hcpp::u8* out, hcpp::u32 w, hcpp::u32 h) noexcept {
        for (hcpp::u32 y = 1; y + 1 < h; ++y)
            for (hcpp::u32 x = 1; x + 1 < w; ++x) {
                const hcpp::i32 gx =
                    -img[(y-1)*w+x-1] - 2*img[y*w+x-1] - img[(y+1)*w+x-1]
                    +img[(y-1)*w+x+1] + 2*img[y*w+x+1] + img[(y+1)*w+x+1];
                const hcpp::i32 gy =
                    -img[(y-1)*w+x-1] - 2*img[(y-1)*w+x] - img[(y-1)*w+x+1]
                    +img[(y+1)*w+x-1] + 2*img[(y+1)*w+x] + img[(y+1)*w+x+1];
                hcpp::u32 m = (gx < 0 ? -gx : gx) + (gy < 0 ? -gy : gy);
                if (m > 255) m = 255;
                out[y * w + x] = static_cast<hcpp::u8>(m);
            }
    }
    hcpp::u8 otsu_threshold(const hcpp::u8* img, hcpp::u32 w, hcpp::u32 h) noexcept {
        hcpp::u32 hist[256] = {};
        for (hcpp::u32 i = 0; i < w * h; ++i) ++hist[img[i]];
        hcpp::u64 total = w * h, sum_all = 0;
        for (int i = 0; i < 256; ++i) sum_all += i * hist[i];
        hcpp::u64 sum_b = 0, w_b = 0, best = 0;
        hcpp::u8 best_t = 127;
        for (int t = 0; t < 256; ++t) {
            w_b += hist[t];
            if (w_b == 0) continue;
            const hcpp::u64 w_f = total - w_b;
            if (w_f == 0) break;
            sum_b += t * hist[t];
            const float m_b = static_cast<float>(sum_b) / w_b;
            const float m_f = static_cast<float>(sum_all - sum_b) / w_f;
            const float diff = m_b - m_f;
            const hcpp::u64 var = static_cast<hcpp::u64>(diff * diff * w_b * w_f / (total * total));
            if (var >= best) { best = var; best_t = static_cast<hcpp::u8>(t); }
        }
        return best_t;
    }
    void threshold(hcpp::u8* img, hcpp::u32 w, hcpp::u32 h, hcpp::u8 t) noexcept {
        for (hcpp::u32 i = 0; i < w * h; ++i) img[i] = img[i] >= t ? 255 : 0;
    }
    bool cv_selftest() noexcept {
        // hand-computed reference: 4x4 image, impulse center
        hcpp::u8 img[16] = {0};
        img[5] = 255;
        hcpp::u8 tmp[16] = {};
        median3(img, 4, 4, tmp);
        const bool med_ok = img[5] == 0;  // median kills the impulse
        hcpp::u8 grad[16] = {};
        img[5] = 255;
        for (int i = 0; i < 16; ++i) img[i] = static_cast<hcpp::u8>(i * 16);
        sobel(img, grad, 4, 4);
        const bool sob_ok = grad[5] > 0;
        serial::write(med_ok && sob_ok ? "cv selftest=ok\r\n" : "cv selftest=fail\r\n");
        return med_ok && sob_ok;
    }
}
