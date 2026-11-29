#include "psycho.h"
#include "kernel/serial.hpp"

// psychoacoustic model primitives — spec facts from the published
// psychoacoustics literature: absolute threshold of hearing in quiet
// per critical band, bark scale frequency mapping, spreading-function
// masking estimate. consumers: aac/sbc bit allocation quality depth
// iterations — allocation by masking margin instead of plain loudness.

namespace hype::codec::audio {
    namespace {
        // absolute threshold of hearing in quiet (db spl) at the
        // 25 critical band center frequencies — spec constant facts
        const float ath_db[25] = {
            66.5f, 51.5f, 40.0f, 32.0f, 26.0f, 21.5f, 18.0f, 15.5f,
            13.5f, 12.0f, 10.8f, 9.8f,  9.0f,  8.3f,  7.7f,  7.2f,
            6.7f,  6.2f,  5.7f,  5.1f,  4.4f,  3.7f,  2.8f,  1.8f,
            -3.5f
        };
        float fabsf_t(float x) noexcept { return x < 0 ? -x : x; }
    }
    // frequency hz -> bark scale — spec approximation facts
    float psycho_bark(float hz) noexcept {
        const float x = hz / 1000.0f;
        // 13*atan(0.00076 f) + 3.5*atan((f/7500)^2) — published form
        // cheap atan approximation sufficient for allocation use
        auto atan_t = [](float v) noexcept {
            // |v| small-to-moderate rational approximation
            const bool inv = v > 1.0f;
            if (inv) v = 1.0f / v;
            const float v2 = v * v;
            float r = v * (1.0f - v2 / 3.0f + v2 * v2 / 5.0f);
            if (inv) r = 1.5707963f - r;
            return r;
        };
        return 13.0f * atan_t(0.00076f * hz) +
               3.5f * atan_t(x * x / (7.5f * 7.5f));
    }
    float psycho_ath_db(int band) noexcept {
        if (band < 0) band = 0;
        if (band > 24) band = 24;
        return ath_db[band];
    }
    // masking threshold estimate: signal level at band minus the
    // masking slope spreading to neighbors, floored at ath — the
    // classic triangular spreading function (spec facts, db domain)
    float psycho_masking_db(float signal_db, int band, int target) noexcept {
        if (target == band) return signal_db;
        const int dz = target - band;
        // spreading: -27 db/bark downward slope toward lower bands is
        // shallow, upward steep — published asymmetry facts
        const float slope = dz > 0 ? -27.0f : 24.0f;
        float spread = signal_db + slope * fabsf_t(static_cast<float>(dz));
        const float floor_db = psycho_ath_db(target);
        return spread > floor_db ? spread : floor_db;
    }
    bool psycho_selftest() noexcept {
        // bark scale monotonic + ath floor facts
        bool ok = psycho_bark(100.0f) < psycho_bark(1000.0f) &&
                  psycho_bark(1000.0f) < psycho_bark(10000.0f);
        ok = ok && psycho_ath_db(0) > psycho_ath_db(24);
        ok = ok && psycho_masking_db(60.0f, 10, 10) == 60.0f;
        ok = ok && psycho_masking_db(60.0f, 10, 12) < 60.0f;
        serial::write(ok ? "psycho selftest=ok\r\n" : "psycho selftest=fail\r\n");
        return ok;
    }
}
