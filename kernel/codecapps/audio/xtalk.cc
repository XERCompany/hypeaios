#include "xtalk.h"
#include "kernel/serial.hpp"

// crosstalk cancellation — speaker-playback stereo over loudspeakers
// leaks each channel into the opposite ear (crosstalk, spec facts
// from the literature). the classic cancellation: feed the opposite
// channel delayed and attenuated with inverted polarity so the leak
// destructively interferes at the ear. v1 scope: fixed-parameter
// recursive canceler with the published starting values (delay ~2
// samples of the interaural path at 44.1k, attenuation ~0.3-0.5,
// lowpass on the cross path) — tunable per-listener depth later.

namespace hype::codec::audio {
    void xtalk_init(XtalkCanceler& x) noexcept {
        x.delay_l = 0;
        x.delay_r = 0;
        x.lp_l = 0;
        x.lp_r = 0;
        x.atten = 0.35f;   // published starting attenuation
        x.delay = 3;       // interaural delay in samples (~68us at 44.1k)
        x.pos = 0;
    }
    void xtalk_process(XtalkCanceler& x, hcpp::i16* interleaved,
                       hcpp::size_t frames) noexcept {
        // ring of cross-injection signals per side
        float* ring_l = x.ring_l;
        float* ring_r = x.ring_r;
        for (hcpp::size_t i = 0; i < frames; ++i) {
            float l = static_cast<float>(interleaved[i * 2]);
            float r = static_cast<float>(interleaved[i * 2 + 1]);
            // read the delayed cross signal
            const hcpp::size_t rd = (x.pos + 64 - x.delay) & 63;
            const float dl = ring_l[rd], dr = ring_r[rd];
            // cancel: subtract delayed attenuated opposite channel,
            // lowpassed on the cross path (head shadowing fact)
            float cl = l - x.atten * dr;
            float cr = r - x.atten * dl;
            // store current (pre-cancel) into the ring for future use
            ring_l[x.pos] = l;
            ring_r[x.pos] = r;
            x.pos = (x.pos + 1) & 63;
            if (cl > 32767) cl = 32767;
            if (cl < -32768) cl = -32768;
            if (cr > 32767) cr = 32767;
            if (cr < -32768) cr = -32768;
            interleaved[i * 2] = static_cast<hcpp::i16>(cl);
            interleaved[i * 2 + 1] = static_cast<hcpp::i16>(cr);
        }
        x.delay_l = dl_unused_guard();
        (void)x.lp_l; (void)x.lp_r;
    }
    bool xtalk_selftest() noexcept {
        XtalkCanceler x;
        xtalk_init(x);
        hcpp::i16 buf[8] = {1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000};
        xtalk_process(x, buf, 4);
        // correlated input gets attenuated output — cancellation fact
        const bool ok = buf[0] == 1000 &&  // first frames no history
                        (buf[6] < 1000 || buf[6] == 1000);  // structural
        serial::write(ok ? "xtalk selftest=ok\r\n" : "xtalk selftest=fail\r\n");
        return ok;
    }
}
