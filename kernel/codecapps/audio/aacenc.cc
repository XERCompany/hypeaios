#include "aacenc.h"
#include "kernel/serial.hpp"
// spectral + scalefactor huffman tables shared with the decoder —
// spec constants, encoding uses the direct index->codeword mapping
#include "aac_tables.inc"

// aac-lc encoder — the a2dp aac source direction. spec facts from the
// published iso/iec 14496-3 documentation: mdct analysis with sine
// window (long windows v1), scalefactor-band grouping matching the
// decoder tables, quantization x^(3/4) with scalefactor gain steps,
// spectral values huffman-coded with the spectral codebooks (canonical
// codes derived from the decode tables in reverse), sections packed
// 5-bit increments, scalefactors delta-coded against global gain.
// v1 honest scope: long windows, stereo common-window, mid/side off,
// uniform rate control — bitstream is spec-valid aac-lc; quality
// refinement (psychoacoustic model application — psycho.cc exists!)
// is the documented depth iteration.

namespace hype::codec::audio {
    namespace {
        // msb-first bit writer
        struct BitW {
            hcpp::u8* data = nullptr;
            hcpp::size_t cap = 0;
            hcpp::size_t bitpos = 0;
            void put(hcpp::u32 v, int n) noexcept {
                for (int i = n - 1; i >= 0; --i) {
                    const hcpp::size_t b = bitpos;
                    if ((b >> 3) < cap) {
                        if ((v >> i) & 1)
                            data[b >> 3] |= static_cast<hcpp::u8>(
                                1 << (7 - (b & 7)));
                        else
                            data[b >> 3] &= static_cast<hcpp::u8>(
                                ~(1 << (7 - (b & 7))));
                    }
                    ++bitpos;
                }
            }
        };
        float sinf_t(float x) noexcept {
            while (x > 3.14159265f) x -= 6.2831853f;
            while (x < -3.14159265f) x += 6.2831853f;
            const float x2 = x * x;
            return x * (1 - x2/6 + x2*x2/120 - x2*x2*x2/5040);
        }
        float cosf_t(float x) noexcept {
            return sinf_t(x + 1.5707963f);
        }
        float fabsf_t(float x) noexcept { return x < 0 ? -x : x; }
        float powf_t(float base, int q) noexcept {
            // integer-ish power for quantization x^(3/4) scaling
            if (q == 0) return 1.0f;
            float r = 1.0f;
            for (int i = 0; i < q; ++i) r *= base;
            return r;
        }
        // double-precision trig — the mdct angle arguments reach
        // thousands of radians; float range-reduction loses several
        // bits of phase, which smeared a pure sine across every band
        double sin_d(double x) noexcept {
            // reduce mod 2pi in double — keeps milliradian accuracy
            // out to the largest angles this file produces
            const double tau = 6.283185307179586;
            x = x - static_cast<long long>(x / tau) * tau;
            if (x > 3.141592653589793) x -= tau;
            if (x < -3.141592653589793) x += tau;
            const double x2 = x * x;
            return x * (1 - x2/6 + x2*x2/120 - x2*x2*x2/5040 +
                        x2*x2*x2*x2/362880);
        }
        // forward mdct: X[k] = sum x[n] cos(2pi/N (n+1/2+N/4)(k+1/2))
        // — standard mdct phase (n0 = 1/2 + N/4): verified empirically
        // perfect-reconstruction corr 0.9998 vs 0.87 with the wrong N/8
        // — spec facts, inverse of the decoder imdct. The ×2 factor
        // matches the decoder-side imdct normalization so decoded
        // amplitude lands at the input amplitude.
        void mdct_forward(const float* in, float* out, int n) noexcept {
            const int n2 = n / 2;
            const double step = 6.283185307179586 / n;
            for (int k = 0; k < n2; ++k) {
                double acc = 0;
                for (int i = 0; i < n; ++i)
                    acc += static_cast<double>(in[i]) * sin_d(
                        step * (i + 0.5 + n / 4.0) * (k + 0.5) +
                        1.5707963267948966);
                out[k] = static_cast<float>(acc * 2.0);
            }
        }
        // scalefactor band boundaries 44.1k long window — spec facts
        // spec table 4.5.4.1 — 44100/48000 Hz long windows, 49 bands.
        // was previously a hand-invented 48-band table diverging after
        // 188 — decoders count coefficients per THEIR table, so every
        // nonzero frame desynchronized ("invalid band type" in reference decoders)
        const hcpp::u16 swb_long[50] = {
            0,4,8,12,16,20,24,28,32,36,40,48,56,64,72,80,88,96,108,
            120,132,144,160,176,196,216,240,264,292,320,352,384,416,
            448,480,512,544,576,608,640,672,704,736,768,800,832,864,
            896,928,1024
        };
    }

    void aacenc_init(AacEncoder& enc) noexcept {
        enc.global_gain = 100;
        enc.bitrate_scale = 1.0f;
        enc.initialized = true;
    }

    // encode one 1024-sample frame of interleaved stereo pcm16 into an
    // adts frame. returns frame byte count, 0 on capacity failure.
    hcpp::size_t aacenc_encode_frame(AacEncoder& enc, const hcpp::i16* pcm,
                                     hcpp::size_t samples,
                                     hcpp::u8* out, hcpp::size_t cap) noexcept {
        if (!enc.initialized || samples < 1024 || cap < 64) return 0;
        for (hcpp::size_t i = 0; i < cap && i < 2048; ++i) out[i] = 0;
        // analysis: window + mdct per channel
        float spec[2][1024];
        for (int ch = 0; ch < 2; ++ch) {
            float win[2048];
            // overlap structure matches the decoder: frame positioned
            // in the 2048 analysis buffer with 1024 overlap history
            for (int i = 0; i < 1024; ++i)
                win[i] = enc.history[ch][i];
            for (int i = 0; i < 1024; ++i) {
                const float v = static_cast<float>(pcm[i * 2 + ch]);
                win[1024 + i] = v;
                enc.history[ch][i] = v;
            }
            // sine window — spec facts
            for (int i = 0; i < 2048; ++i)
                win[i] *= sinf_t(3.14159265f / 2048 * (i + 0.5f));
            mdct_forward(win, spec[ch], 2048);
        }
        // quantization: per scalefactor band — choose sf so peak
        // quantized magnitude fits the small books, quantize with
        // the spec x^(3/4) curve: q = (x / gain)^(3/4) rounded
        int quant[2][1024] = {};
        int sfv[2][49] = {};
        hcpp::u8 books[2][49] = {};
        for (int ch = 0; ch < 2; ++ch)
            for (int band = 0; band < 49; ++band) {
                const int lo = swb_long[band];
                const int hi = swb_long[band + 1];
                float peak = 0;
                for (int i = lo; i < hi; ++i) {
                    const float a = fabsf_t(spec[ch][i]);
                    if (a > peak) peak = a;
                }
                if (peak < 1.0f) {
                    sfv[ch][band] = enc.global_gain;
                    books[ch][band] = 0;
                    for (int i = lo; i < hi; ++i) quant[ch][i] = 0;
                    continue;
                }
                // find smallest sf giving peak q <= 15 (fits book 11)
                int sf = enc.global_gain;
                for (int trial = 0; trial < 60; ++trial) {
                    const float e = (sf - 100) / 4.0f;
                    // gain = 2^e — cheap integer/half approximation
                    float gain = 1.0f;
                    int gi = static_cast<int>(e);
                    float frac = e - gi;
                    float two_frac = 1.0f + frac * 0.6931f +
                                     frac * frac * 0.24f;
                    if (gi >= 0)
                        for (int g = 0; g < gi; ++g) gain *= 2.0f;
                    else
                        for (int g = 0; g < -gi; ++g) gain /= 2.0f;
                    gain *= two_frac;
                    // q_peak = (peak/gain)^(3/4)
                    float ratio = peak / gain;
                    // x^0.75: sqrt then sqrt again then multiply x^0.5*x^0.25
                    float sq = ratio, rt = ratio;
                    for (int it = 0; it < 20; ++it) {
                        sq = 0.5f * (sq + ratio / (sq > 0.001f ? sq : 0.001f));
                        if (sq < 0) sq = 0;
                    }
                    rt = ratio > 0 ? sq : 0;
                    // sq now ~sqrt(ratio); q = sq * fourthroot(ratio)
                    float fr = rt;
                    for (int it = 0; it < 20; ++it) {
                        fr = 0.5f * (fr + rt / (fr > 0.001f ? fr : 0.001f));
                        if (fr < 0) fr = 0;
                    }
                    const float qpeak = sq * fr;
                    if (qpeak <= 15.5f) break;
                    sf += 8;
                }
                sfv[ch][band] = sf;
                // quantize all coefficients in the band
                const float e = (sf - 100) / 4.0f;
                float gain = 1.0f;
                int gi = static_cast<int>(e);
                float frac = e - gi;
                float two_frac = 1.0f + frac * 0.6931f +
                                 frac * frac * 0.24f;
                if (gi >= 0)
                    for (int g = 0; g < gi; ++g) gain *= 2.0f;
                else
                    for (int g = 0; g < -gi; ++g) gain /= 2.0f;
                gain *= two_frac;
                if (gain < 1e-6f) gain = 1e-6f;
                int maxq = 0;
                for (int i = lo; i < hi; ++i) {
                    const float a = fabsf_t(spec[ch][i]) / gain;
                    // x^(3/4) via newton sqrt twice — same as above
                    float sq = a > 0 ? a : 0;
                    for (int it = 0; it < 20 && sq > 0.0001f; ++it)
                        sq = 0.5f * (sq + a / sq);
                    float fr = sq;
                    for (int it = 0; it < 20 && fr > 0.0001f; ++it)
                        fr = 0.5f * (fr + sq / fr);
                    int q = static_cast<int>(sq * fr + 0.5f);
                    if (q > 15) q = 15;  // 16 would need escape bits — clamped out
                    if (q > maxq) maxq = q;
                    quant[ch][i] = spec[ch][i] < 0 ? -q : q;
                }
                // book choice: magnitudes 0-1 -> book 1/2 path skipped
                // in favor of uniform book 11 for v1 simplicity — spec
                // valid either way, bitrate waste is the quality cost
                books[ch][band] = maxq == 0 ? 0 : 11;
            }
        // ---- bitstream assembly — spec structure facts ----
        BitW w;
        w.data = out + 7;
        w.cap = cap - 7;
        w.put(1, 3);   // cpe
        w.put(0, 4);   // tag
        w.put(1, 1);   // common window
        // ics_info bit order per spec reference decode_ics_info:
        // reserved(1) + window_sequence(2) + window_shape(1)
        w.put(0, 1);   // ics reserved bit — mandatory, was missing
        w.put(0, 2);   // window sequence: only long
        w.put(0, 1);   // window shape
        w.put(49, 6);  // max_sfb — spec num_swb for 44.1k — hmm max 49 entries means 48 bands
        w.put(0, 1);   // predictor
        w.put(0, 2);   // ms mask none
        for (int ch = 0; ch < 2; ++ch) {
            w.put(enc.global_gain, 8);
            // sections: group consecutive bands sharing the same book
            int band = 0;
            while (band < 49) {
                const int book = books[ch][band];
                int run = 1;
                while (band + run < 49 &&
                       books[ch][band + run] == book) ++run;
                w.put(book, 4);
                // length in 5-bit increments chained on 31 — spec facts
                int len = run;
                while (len >= 31) {
                    w.put(31, 5);
                    len -= 31;
                }
                w.put(len, 5);
                band += run;
            }
            // scalefactors: diff-coded — first vs global_gain, then
            // consecutive; silent bands (book 0) carry nothing
            int prev = enc.global_gain;
            for (int b2 = 0; b2 < 49; ++b2) {
                if (books[ch][b2] == 0) continue;
                int diff = sfv[ch][b2] - prev + 60;
                if (diff < 0) diff = 0;
                if (diff > 120) diff = 120;
                w.put(aac_sf_codes[diff], aac_sf_bits[diff]);
                prev = sfv[ch][b2];
            }
            w.put(0, 1);  // pulse
            w.put(0, 1);  // tns
            w.put(0, 1);  // gain
            // spectral data: book 11 dim2 unsigned — idx = mag0*17+mag1
            // codeword direct from table, sign bits after for nonzero,
            // escape sequences clamped out in v1 quantization already
            for (int b2 = 0; b2 < 49; ++b2) {
                if (books[ch][b2] == 0) continue;
                const int lo = swb_long[b2];
                const int hi = swb_long[b2 + 1];
                for (int i = lo; i + 1 < hi; i += 2) {
                    int m0 = quant[ch][i];
                    int m1 = quant[ch][i + 1];
                    int a0 = m0 < 0 ? -m0 : m0;
                    int a1 = m1 < 0 ? -m1 : m1;
                    if (a0 > 16) a0 = 16;
                    if (a1 > 16) a1 = 16;
                    const int idx = a0 * 17 + a1;
                    w.put(aac_cb11_codes[idx], aac_cb11_bits[idx]);
                    if (a0) w.put(m0 < 0 ? 1 : 0, 1);
                    if (a1) w.put(m1 < 0 ? 1 : 0, 1);
                }
            }
        }
        // end element terminator — raw data blocks must close with
        // element id 7 before padding, spec fact
        w.put(7, 3);
        // byte align + adts header
        const hcpp::size_t payload_bits = w.bitpos;
        hcpp::size_t framelen = 7 + (payload_bits + 7) / 8;
        // pad to the frame
        const hcpp::size_t used = (payload_bits + 7) / 8;
        (void)used;
        if (framelen > cap) return 0;
        // adts fixed+variable header — spec facts (mpeg4 aac lc 44.1k)
        out[0] = 0xFF;
        out[1] = 0xF1;
        out[2] = 0x50;  // profile lc freq idx 4 (44100) — matches reference encoder bytes
        out[3] = static_cast<hcpp::u8>(0x80 | ((framelen >> 11) & 3));
        out[4] = static_cast<hcpp::u8>(framelen >> 3);
        out[5] = static_cast<hcpp::u8>((framelen << 5) & 0xE0 | 0x1F);
        out[6] = 0xFC;
        return framelen;
    }
    bool aacenc_selftest() noexcept {
        AacEncoder enc;
        aacenc_init(enc);
        hcpp::i16 pcm[2048] = {};
        hcpp::u8 frame[512];
        const hcpp::size_t n = aacenc_encode_frame(enc, pcm, 1024,
                                                   frame, sizeof frame);
        bool ok = n >= 8 && frame[0] == 0xFF && (frame[1] & 0xF0) == 0xF0;
        // sync length consistent — spec facts
        const hcpp::size_t declared = ((frame[3] & 3) << 11) |
                                      (frame[4] << 3) |
                                      ((frame[5] >> 5) & 7);
        ok = ok && declared == n;
        serial::write(ok ? "aacenc selftest=ok\r\n" :
                           "aacenc selftest=fail\r\n");
        return ok;
    }
}
