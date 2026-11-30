#include "aac.h"
#include "kernel/serial.hpp"

// spectral huffman tables — spec facts (ISO/IEC 14496-3 part 3)
#include "aac_tables.inc"

namespace hype::codec::audio {


    namespace {

        struct BitReader {
            const hcpp::u8* data;
            hcpp::size_t len;
            hcpp::size_t bitpos = 0;

            hcpp::u32 bits(hcpp::u8 n) noexcept {
                hcpp::u32 v = 0;
                for (hcpp::u8 i = 0; i < n; ++i) {
                    v <<= 1;
                    const hcpp::size_t byte = (bitpos + i) / 8;
                    if (byte < len)
                        v |= (data[byte] >> (7 - ((bitpos + i) % 8))) & 1;
                }
                bitpos += n;
                return v;
            }
        };

        // canonical huffman decode: the spec tables give codeword+len
        // per symbol; walk bit lengths comparing accumulated bits.
        // slow but exact — fast vlc tables are a later optimization.
        template <typename CodeT>
        int huff_decode(BitReader& br, const CodeT* codes, const hcpp::u8* bitsl,
                        int count) noexcept {
            hcpp::u32 acc = 0;
            for (int l = 1; l <= 19; ++l) {
                acc = (acc << 1) | br.bits(1);
                for (int s = 0; s < count; ++s) {
                    if (bitsl[s] == l && static_cast<hcpp::u32>(codes[s]) == acc)
                        return s;
                }
            }
            return -1;
        }

        constexpr float aac_pow43[8] = {
            // x^(4/3) is only needed for small integer magnitudes in
            // practice; compute generally via powf fallback below
            0.f, 1.f, 2.5198421f, 4.32674871f, 6.34960421f,
            8.54987973f, 10.9027236f, 13.3905183f
        };

        float inv_quant_signed(int q) noexcept {
            if (q == 0) return 0.f;
            const int m = q < 0 ? -q : q;
            float mag;
            if (m < 8) mag = aac_pow43[m];
            else {
                // m^(4/3) = m * m^(1/3); newton for cube root
                float r = static_cast<float>(m);
                for (int i = 0; i < 12; ++i)
                    r = (2.f * r + static_cast<float>(m) / (r * r)) / 3.f;
                mag = static_cast<float>(m) * r;
            }
            return q < 0 ? -mag : mag;
        }

        float pow2_sf(int sf) noexcept {
            // 2^((sf-100)/4) scalefactor gain
            const float e = (sf - 100) / 4.0f;
            const int i = static_cast<int>(e);
            float frac = e - static_cast<float>(i);
            // 2^frac via taylor on exp2: use bit tricks — simple powf
            // replacement: exp2(x) = exp(x*ln2)
            float x = frac * 0.69314718f;
            float term = 1.f, sum = 1.f;
            for (int k = 1; k < 10; ++k) {
                term *= x / k;
                sum += term;
            }
            float base = static_cast<float>(1 << 0);
            if (i >= 0) {
                for (int k = 0; k < i; ++k) base *= 2.f;
            } else {
                for (int k = 0; k < -i; ++k) base /= 2.f;
            }
            return base * sum;
        }

        // sine window coefficients generated on demand
        float sine_win(int i, int n) noexcept {
            // sin(pi/n * (i+0.5)); 6-term taylor over reduced range
            float x = 3.14159265358979f / n * (i + 0.5f);
            // reduce to [-pi/2, pi/2]
            while (x > 1.5707963f) x = 3.14159265f - x;
            while (x < -1.5707963f) x = -3.14159265f - x;
            const float x2 = x * x;
            float term = x, sum = x;
            for (int k = 1; k < 7; ++k) {
                term *= -x2 / ((2 * k) * (2 * k + 1));
                sum += term;
            }
            return sum;
        }

        float cosf_t(float x) noexcept {
            while (x > 3.14159265f) x -= 6.28318531f;
            while (x < -3.14159265f) x += 6.28318531f;
            const float x2 = x * x;
            float term = 1.f, sum = 1.f;
            for (int k = 1; k < 8; ++k) {
                term *= -x2 / ((2 * k - 1) * (2 * k));
                sum += term;
            }
            return sum;
        }

        // double-precision cosine for imdct phase arguments: they reach
        // thousands of radians where float range reduction destroys the
        // phase entirely (same failure class as the encoder mdct had)
        double cosd_t(double x) noexcept {
            while (x > 3.14159265358979) x -= 6.283185307179586;
            while (x < -3.14159265358979) x += 6.283185307179586;
            const double x2 = x * x;
            double term = 1.0, sum = 1.0;
            for (int k = 1; k < 12; ++k) {
                term *= -x2 / ((2 * k - 1) * (2 * k));
                sum += term;
            }
            return sum;
        }

        // imdct n/2 spectral -> n time samples (slow direct form —
        // honest v1; fft optimization is a documented later step)
        void imdct(const float* spec, float* time, int n) noexcept {
            // spec form: x[n] = (2/N) sum X[k] cos(2pi/N (n+1/2+N/4)(k+1/2))
            // — n0 = 1/2 + N/4 standard mdct phase (was N/8, wrong)
            const int n2 = n / 2;
            const float scale = 2.f / n;
            for (int i = 0; i < n; ++i) {
                double acc = 0.0;
                for (int k = 0; k < n2; ++k) {
                    const double phase = 6.283185307179586 / n *
                        (i + 0.5 + n / 4.0) * (k + 0.5);
                    acc += spec[k] * cosd_t(phase);
                }
                time[i] = static_cast<float>(acc * scale);
            }
        }

        const hcpp::u16* const spectral_codes[11] = {
            aac_cb1_codes, aac_cb2_codes, aac_cb3_codes, aac_cb4_codes,
            aac_cb5_codes, aac_cb6_codes, aac_cb7_codes, aac_cb8_codes,
            aac_cb9_codes, aac_cb10_codes, aac_cb11_codes
        };
        const hcpp::u8* const spectral_bits[11] = {
            aac_cb1_bits, aac_cb2_bits, aac_cb3_bits, aac_cb4_bits,
            aac_cb5_bits, aac_cb6_bits, aac_cb7_bits, aac_cb8_bits,
            aac_cb9_bits, aac_cb10_bits, aac_cb11_bits
        };
        // dimension and unsigned-ness per book: books 1-4 quad dim4
        // unsigned; 5-6 pair dim2 unsigned; 7-8 pair dim2 unsigned;
        // 9-10 pair dim2 unsigned escape; 11 pair dim1 unsigned escape
        constexpr int book_dim[11] = {4,4,4,4,2,2,2,2,2,2,2};
        constexpr bool book_signed[11] = {false,false,true,true,false,true,false,true,false,false,false};

        struct ChannelState {
            int max_sfb = 0;
            int num_groups = 0;
            int num_windows = 0;
            int group_len[8] = {};
            int window_sequence = 0;  // 0 long, 2 eight_short
            hcpp::u8 cb[8][64];       // codebook per group/sfb
            int sf[8][64];            // scalefactors
            hcpp::u8 ms_used[8][64];  // ms mask for cpe
            int ms_mask = 0;
            float spec[1024];
        };

        // decode one individual channel stream (long windows only v1)
        bool decode_ics(BitReader& br, ChannelState& ch, bool common_window,
                        const ChannelState* shared) noexcept {
            if (common_window && shared != nullptr) {
                ch.max_sfb = shared->max_sfb;
                ch.num_groups = shared->num_groups;
                ch.num_windows = shared->num_windows;
                ch.ms_mask = shared->ms_mask;
                for (int g = 0; g < 8; ++g)
                    for (int s = 0; s < 64; ++s) {
                        ch.ms_used[g][s] = shared->ms_used[g][s];
                    }
            } else {
                br.bits(1);  // global_gain handled below as part of sf
                // actually first bit IS 8 bits global gain — handled by
                // caller layout; here we parse ics info inline
                return false;  // caller must use decode_ics_full
            }
            return true;
        }

        // spectral decode — vector-table driven per spec semantics:
        // books pair up (1,2)(3,4)...(11); within a pair the digit
        // alphabet is identical, only the huffman tree statistics
        // differ. sign behavior per PAIR: books 1-2 signed quad
        // embedded, 3-4 unsigned quad + nnz sign bits, 5-6 signed
        // pair embedded, 7-10 unsigned pair + signs, 11 unsigned +
        // escape sequences.
        const float* const vec_for[11] = {
            aac_vec0, aac_vec0, aac_vec2, aac_vec2, aac_vec4,
            aac_vec4, aac_vec6, aac_vec6, aac_vec8, aac_vec8, aac_vec10
        };
        constexpr int book_count[11] = {81,81,81,81,81,81,64,64,169,169,289};
        constexpr bool book_unsigned[11] = {
            false,false,true,true,false,false,true,true,true,true,true
        };
        constexpr int book_escape_digit[11] = {
            0,0,0,0,0,0,0,0,12,12,16
        };

        void decode_spectrum(BitReader& br, ChannelState& ch,
                             const hcpp::u16* swb_long,
                             const hcpp::u16* swb_short) noexcept {
            for (int i = 0; i < 1024; ++i) ch.spec[i] = 0.f;
            const bool is_short = ch.window_sequence == 2;
            // walk groups; for short windows coefficients interleave
            // by window inside each (group,sfb) section
            int win_base = 0;  // first window index of current group
            for (int g = 0; g < ch.num_groups; ++g) {
                const int glen = is_short ? ch.group_len[g] : 1;
                for (int sfb = 0; sfb < ch.max_sfb; ++sfb) {
                    const hcpp::u8 cb = ch.cb[g][sfb];
                    if (cb == 0 || cb > 11) continue;
                    const int bk = cb - 1;
                    const int dim = book_dim[bk];
                    const float* vec = vec_for[bk];
                    const int count = book_count[bk];
                    if (!is_short) {
                        const int width = swb_long[sfb + 1] - swb_long[sfb];
                        const int base = swb_long[sfb];
                        for (int w = 0; w + dim <= width; w += dim) {
                            const int idx = huff_decode(br, spectral_codes[bk],
                                                        spectral_bits[bk], count);
                            if (idx < 0) return;
                            float vals[4];
                            int nnz = 0;
                            bool esc[4] = {};
                            for (int j = 0; j < dim; ++j) {
                                vals[j] = vec[idx * dim + j];
                                bool is_max = false;
                                if (book_escape_digit[bk] != 0) {
                                    const int mod = book_escape_digit[bk] + 1;
                                    const int dj = j == 0 ? idx / mod : idx % mod;
                                    is_max = dj == book_escape_digit[bk];
                                }
                                esc[j] = is_max;
                                if (vals[j] != 0.f || is_max) ++nnz;
                            }
                            hcpp::u32 signbits = 0;
                            if (book_unsigned[bk] && nnz != 0)
                                signbits = br.bits(static_cast<hcpp::u8>(nnz));
                            int sbpos = nnz - 1;
                            for (int j = 0; j < dim; ++j) {
                                float v = vals[j];
                                if (book_unsigned[bk] && (v != 0.f || esc[j])) {
                                    if ((signbits >> sbpos) & 1) v = -v;
                                    --sbpos;
                                }
                                if (esc[j]) {
                                    int ones = 0;
                                    while (br.bits(1) != 0 && ones < 9) ++ones;
                                    const int ext = ones + 4;
                                    hcpp::u32 extra = br.bits(static_cast<hcpp::u8>(ext));
                                    const float mag = static_cast<float>((1u << ext) + extra);
                                    v = v < 0.f ? -mag : mag;
                                }
                                if (base + w + j < 1024)
                                    ch.spec[base + w + j] = v;
                            }
                        }
                    } else {
                        // short windows: for each window in the group,
                        // decode the sfb band coefficients — ordering
                        // is section-major, then window, then bin
                        const int width = swb_short[sfb + 1] - swb_short[sfb];
                        const int band = swb_short[sfb];
                        for (int win = 0; win < glen; ++win) {
                            for (int w = 0; w + dim <= width; w += dim) {
                                const int idx = huff_decode(br, spectral_codes[bk],
                                                            spectral_bits[bk], count);
                                if (idx < 0) return;
                                float vals[4];
                                int nnz = 0;
                                bool esc[4] = {};
                                for (int j = 0; j < dim; ++j) {
                                    vals[j] = vec[idx * dim + j];
                                    bool is_max = false;
                                    if (book_escape_digit[bk] != 0) {
                                        const int mod = book_escape_digit[bk] + 1;
                                        const int dj = j == 0 ? idx / mod : idx % mod;
                                        is_max = dj == book_escape_digit[bk];
                                    }
                                    esc[j] = is_max;
                                    if (vals[j] != 0.f || is_max) ++nnz;
                                }
                                hcpp::u32 signbits = 0;
                                if (book_unsigned[bk] && nnz != 0)
                                    signbits = br.bits(static_cast<hcpp::u8>(nnz));
                                int sbpos = nnz - 1;
                                for (int j = 0; j < dim; ++j) {
                                    float v = vals[j];
                                    if (book_unsigned[bk] && (v != 0.f || esc[j])) {
                                        if ((signbits >> sbpos) & 1) v = -v;
                                        --sbpos;
                                    }
                                    if (esc[j]) {
                                        int ones = 0;
                                        while (br.bits(1) != 0 && ones < 9) ++ones;
                                        const int ext = ones + 4;
                                        hcpp::u32 extra = br.bits(static_cast<hcpp::u8>(ext));
                                        const float mag = static_cast<float>((1u << ext) + extra);
                                        v = v < 0.f ? -mag : mag;
                                    }
                                    // coefficient lives in window
                                    // (win_base+win) at band+w+j
                                    const int pos = (win_base + win) * 128 +
                                                    band + w + j;
                                    if (pos < 1024) ch.spec[pos] = v;
                                }
                            }
                        }
                    }
                }
                win_base += glen;
            }
        }

    }  // namespace

    hcpp::size_t aac_parse_adts(const hcpp::u8* data, hcpp::size_t len,
                                AacFrameInfo& info) noexcept {
        if (len < 7 || data[0] != 0xFF || (data[1] & 0xF0) != 0xF0) {
            info.valid = false;
            return 0;
        }
        const bool crc_absent = (data[1] & 1) != 0;
        info.profile = (data[2] >> 6) & 3;
        info.sample_index = (data[2] >> 2) & 0xF;
        info.channels = ((data[2] & 1) << 2) | ((data[3] >> 6) & 3);
        info.frame_length = ((data[3] & 3) << 11) | (data[4] << 3) |
                            ((data[5] >> 5) & 7);
        info.valid = true;
        return crc_absent ? 7 : 9;
    }

    void aac_init(AacDecoder& dec) noexcept {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 1024; ++i)
                dec.overlap[c][i] = 0.f;
        dec.initialized = true;
    }

    hcpp::size_t aac_decode_frame(AacDecoder& dec,
                                  const hcpp::u8* data, hcpp::size_t len,
                                  hcpp::i16* pcm_out, hcpp::size_t cap) noexcept {
        AacFrameInfo info;
        const hcpp::size_t hdr = aac_parse_adts(data, len, info);
        if (!info.valid || info.frame_length > len || hdr == 0) return 0;
        if (info.channels < 1 || info.channels > 2) return 0;
        if (!dec.initialized) aac_init(dec);

        static const hcpp::u32 rates[13] = {
            96000, 88200, 64000, 48000, 44100, 32000, 24000,
            22050, 16000, 12000, 11025, 8000, 7350
        };
        if (info.sample_index < 13)
            dec.sample_rate = rates[info.sample_index];
        dec.channels = info.channels;

        BitReader br{data + hdr, info.frame_length - hdr, 0};

        ChannelState ch[2];
        int nch = 0;
        bool saw_end = false;
        bool unsupported = false;

        while (!saw_end && br.bitpos + 3 < br.len * 8 && nch < 2) {
            const hcpp::u8 elem = static_cast<hcpp::u8>(br.bits(3));
            if (elem == 7) { saw_end = true; break; }
            if (elem == 6) {  // fill
                hcpp::u8 cnt = static_cast<hcpp::u8>(br.bits(4));
                if (cnt == 15) cnt = static_cast<hcpp::u8>(cnt + br.bits(8) - 1);
                for (int i = 0; i < cnt; ++i) br.bits(8);
                continue;
            }
            if (elem != 0 && elem != 1) return 0;
            br.bits(4);  // instance tag

            const bool cpe = elem == 1;
            const int slots = cpe ? 2 : 1;

            // cpe syntax: common_window flag then shared ics_info
            bool common_window = false;
            if (cpe) common_window = br.bits(1) != 0;

            // ics info parse lambda-equivalent (macro-ish inline):
            // returns false when unsupported; fills max_sfb
            int max_sfb = 0;
            {
                br.bits(1);                       // ics reserved
                const hcpp::u8 wseq =
                    static_cast<hcpp::u8>(br.bits(2));
                br.bits(1);                       // window shape
                if (wseq == 0) {
                    max_sfb = static_cast<int>(br.bits(6));
                    br.bits(1);                   // predictor absent (lc)
                    for (int sc = 0; sc < slots; ++sc) {
                        ch[sc].max_sfb = max_sfb;
                        ch[sc].num_groups = 1;
                        ch[sc].num_windows = 1;
                        ch[sc].group_len[0] = 1;
                        ch[sc].window_sequence = 0;
                    }
                } else if (wseq == 2) {
                    // eight_short: 4-bit max_sfb then 7 grouping bits;
                    // bit set means the NEXT window starts a new group
                    max_sfb = static_cast<int>(br.bits(4));
                    hcpp::u8 group_bits = static_cast<hcpp::u8>(br.bits(7));
                    // grouping bits: bit SET extends the current
                    // group by one window, bit CLEAR closes it and
                    // starts a new one (reference-verified semantics)
                    int glen[8] = {};
                    int groups = 1;
                    glen[0] = 1;
                    for (int w = 0; w < 7; ++w) {
                        if ((group_bits >> (6 - w)) & 1)
                            ++glen[groups - 1];
                        else {
                            ++groups;
                            glen[groups - 1] = 1;
                        }
                    }
                    for (int sc = 0; sc < slots; ++sc) {
                        ch[sc].max_sfb = max_sfb;
                        ch[sc].num_groups = groups;
                        ch[sc].num_windows = 8;
                        ch[sc].window_sequence = 2;
                        for (int gi = 0; gi < 8; ++gi) ch[sc].group_len[gi] = glen[gi];
                    }
                } else {
                    // start(1)/stop(3) transition frames parse exactly
                    // like long windows: 6-bit max_sfb, no grouping —
                    // only the reconstruction window shape differs
                    max_sfb = static_cast<int>(br.bits(6));
                    br.bits(1);
                    for (int sc = 0; sc < slots; ++sc) {
                        ch[sc].max_sfb = max_sfb;
                        ch[sc].num_groups = 1;
                        ch[sc].num_windows = 1;
                        ch[sc].group_len[0] = 1;
                        ch[sc].window_sequence = wseq;
                    }
                }
            }
            const int num_groups = ch[0].num_groups;
            const int num_windows = ch[0].num_windows;
            max_sfb = ch[0].max_sfb;
            (void)num_groups; (void)num_windows;
            int ms_mask = 0;
            if (cpe && common_window) {
                ms_mask = static_cast<int>(br.bits(2));
                ch[0].ms_mask = ms_mask;
                ch[1].ms_mask = ms_mask;
                if (ms_mask == 1) {
                    // ms_used bits exist per (group,sfb) — count is
                    // num_groups * max_sfb for short windows
                    for (int g = 0; g < ch[0].num_groups; ++g)
                        for (int sfb = 0; sfb < max_sfb && sfb < 64; ++sfb) {
                            const hcpp::u8 u =
                                static_cast<hcpp::u8>(br.bits(1));
                            ch[0].ms_used[g][sfb] = u;
                            ch[1].ms_used[g][sfb] = u;
                        }
                }
            }

            // per-channel: global_gain -> sections -> scalefactors
            // -> pulse/tns/gain flags -> spectrum. the spec interleaves
            // these per channel, so loop channels twice: first parse
            // headers for both, then decode spectra in order — the
            // bitstream actually carries ALL of ch0 then ALL of ch1,
            // so parse+decode strictly per channel below.
            for (int sc = 0; sc < slots; ++sc) {
                const int global_gain = static_cast<int>(br.bits(8));
                if (sc == 1 && !common_window) {
                    // independent ics info for ch1 — v1 handles only
                    // the common case; non-common is rare for lc
                    br.bits(1);
                    const hcpp::u8 wseq =
                        static_cast<hcpp::u8>(br.bits(2));
                    br.bits(1);
                    if (wseq != 0) return 0;
                    ch[1].max_sfb = static_cast<int>(br.bits(6));
                    br.bits(1);
                    max_sfb = ch[1].max_sfb > max_sfb ?
                        ch[1].max_sfb : max_sfb;
                }

                // section data per group; length increments are
                // 5 bits long-window / 3 bits short-window, chaining
                // on the all-ones value
                for (int g = 0; g < ch[sc].num_groups; ++g) {
                    int sfb = 0;
                    const int ms = ch[sc].max_sfb;
                    const int lbits = ch[sc].window_sequence == 2 ? 3 : 5;
                    const int lmax = (1 << lbits) - 1;
                    while (sfb < ms) {
                        hcpp::u8 cb = static_cast<hcpp::u8>(br.bits(4));
                        int incr = static_cast<int>(br.bits(static_cast<hcpp::u8>(lbits)));
                        int len = incr;
                        while (incr == lmax) {
                            incr = static_cast<int>(br.bits(static_cast<hcpp::u8>(lbits)));
                            len += incr;
                        }
                        if (len < 1) len = 1;
                        for (int l = 0; l < len && sfb + l < 64; ++l)
                            ch[sc].cb[g][sfb + l] = cb;
                        sfb += len;
                    }
                }

                // scalefactors: huffman diff chain, zero books skip;
                // first diff applies against global_gain directly
                {
                    int prev = global_gain;
                    for (int g = 0; g < ch[sc].num_groups; ++g)
                        for (int sfb = 0; sfb < ch[sc].max_sfb; ++sfb) {
                            const hcpp::u8 cb = ch[sc].cb[g][sfb];
                            if (cb == 0) {
                                ch[sc].sf[g][sfb] = prev;
                                continue;
                            }
                            const int diff = huff_decode(br, aac_sf_codes,
                                                         aac_sf_bits, 121);
                            if (diff < 0) return 0;
                            prev = prev + diff - 60;
                            ch[sc].sf[g][sfb] = prev;
                        }
                }

                // pulse / tns / gain control presence flags — lc uses
                // none in practice but bits must be consumed
                if (br.bits(1)) return 0;
                if (br.bits(1)) {           // tns present
                    // skip tns data for long windows: 1 bit filt, then
                    // per-filter coeffs — parse minimally (max 1 filt)
                    for (int w = 0; w < ch[sc].num_windows; ++w) {
                        const int nfilt = static_cast<int>(br.bits(1));
                        for (int fl = 0; fl < nfilt; ++fl) {
                            br.bits(1);  // coef_res high bit handled raw
                            const int length =
                                static_cast<int>(br.bits(6));
                            (void)length;
                            const int order =
                                static_cast<int>(br.bits(5));
                            if (order != 0) {
                                br.bits(1);  // direction
                                const int compress = static_cast<int>(br.bits(1));
                                const int coefbits = static_cast<int>(br.bits(4));
                                int cbd = (coefbits - compress) + 2;
                                for (int c = 0; c < order; ++c)
                                    br.bits(static_cast<hcpp::u8>(cbd));
                            }
                        }
                    }
                }
                if (br.bits(1)) return 0;

                // spectral data for this channel
                decode_spectrum(br, ch[sc], aac_swb_long, aac_swb_short);
                // apply scalefactor gain per band — short windows
                // apply per (group,sfb) across the interleaved layout
                if (ch[sc].window_sequence == 2) {
                    int win_base = 0;
                    for (int g = 0; g < ch[sc].num_groups; ++g) {
                        const int glen = ch[sc].group_len[g];
                        for (int sfb = 0; sfb < ch[sc].max_sfb; ++sfb) {
                            if (ch[sc].cb[g][sfb] == 0) continue;
                            const float gain = pow2_sf(ch[sc].sf[g][sfb]);
                            const int lo = aac_swb_short[sfb];
                            const int hi = aac_swb_short[sfb + 1];
                            for (int win = 0; win < glen; ++win)
                                for (int i = lo; i < hi; ++i) {
                                    const int pos = (win_base + win) * 128 + i;
                                    if (pos < 1024) ch[sc].spec[pos] *= gain;
                                }
                        }
                        win_base += glen;
                    }
                } else {
                    for (int sfb = 0; sfb < ch[sc].max_sfb; ++sfb) {
                        if (ch[sc].cb[0][sfb] == 0) continue;
                        const float g = pow2_sf(ch[sc].sf[0][sfb]);
                        const int lo = aac_swb_long[sfb];
                        const int hi = aac_swb_long[sfb + 1];
                        for (int i = lo; i < hi && i < 1024; ++i)
                            ch[sc].spec[i] *= g;
                    }
                }
            }

            // --- ms stereo ---
            if (cpe && ms_mask != 0) {
                if (ch[0].window_sequence == 2) {
                    // short windows: ms per (group,sfb) across the
                    // interleaved window layout — coefficients at
                    // (win_base+win)*128+bin
                    int win_base = 0;
                    for (int g = 0; g < ch[0].num_groups; ++g) {
                        const int glen = ch[0].group_len[g];
                        for (int sfb = 0; sfb < ch[0].max_sfb; ++sfb) {
                            const bool use = ms_mask == 2 ||
                                             ch[0].ms_used[g][sfb];
                            if (!use) continue;
                            const int lo = aac_swb_short[sfb];
                            const int hi = aac_swb_short[sfb + 1];
                            for (int win = 0; win < glen; ++win)
                                for (int i = lo; i < hi; ++i) {
                                    const int pos =
                                        (win_base + win) * 128 + i;
                                    if (pos >= 1024) continue;
                                    const float m = ch[0].spec[pos];
                                    const float s2 = ch[1].spec[pos];
                                    ch[0].spec[pos] = 0.5f * (m + s2);
                                    ch[1].spec[pos] = 0.5f * (m - s2);
                                }
                        }
                        win_base += glen;
                    }
                } else {
                    for (int sfb = 0; sfb < max_sfb; ++sfb) {
                        const bool use = ms_mask == 2 ||
                                         ch[0].ms_used[0][sfb];
                        if (!use) continue;
                        const int lo = aac_swb_long[sfb];
                        const int hi = aac_swb_long[sfb + 1];
                        for (int i = lo; i < hi && i < 1024; ++i) {
                            const float m = ch[0].spec[i];
                            const float s2 = ch[1].spec[i];
                            ch[0].spec[i] = 0.5f * (m + s2);
                            ch[1].spec[i] = 0.5f * (m - s2);
                        }
                    }
                }
            }

            // --- imdct + window + overlap-add ---
            for (int s = 0; s < slots; ++s) {
                if (ch[s].window_sequence == 2) {
                    // 8 short windows: imdct-256 each, positioned at
                    // 448 + 128*w in the 2048 reconstruction buffer,
                    // short sine windows, overlap-added into frame
                    float frame[2048] = {};
                    for (int w = 0; w < 8; ++w) {
                        float time[256];
                        imdct(ch[s].spec + w * 128, time, 256);
                        const int off = 448 + 128 * w;
                        for (int i = 0; i < 256; ++i)
                            frame[off + i] += time[i] * sine_win(i, 256);
                    }
                    for (int i = 0; i < 1024; ++i) {
                        const float v = frame[i] + dec.overlap[s][i];
                        if (static_cast<hcpp::size_t>(i) < cap) {
                            float c = v;
                            if (c > 32000.f) c = 32000.f;
                            if (c < -32000.f) c = -32000.f;
                            pcm_out[info.channels == 2 ? i * 2 + s : i] =
                                static_cast<hcpp::i16>(c);
                        }
                        dec.overlap[s][i] = frame[i + 1024];
                    }
                } else {
                    float time[2048];
                    imdct(ch[s].spec, time, 2048);
                    // window shape by sequence: long sine plain, or the
                    // start/stop transition shapes — long slope on one
                    // side, flat-448, then short-slope 128, flat rest.
                    // (shapes per spec reconstruction facts)
                    const int seq = ch[s].window_sequence;
                    for (int i = 0; i < 2048; ++i) {
                        float w;
                        if (seq == 1) {
                            // start: rising long half, flat, short fall
                            if (i < 1024) w = sine_win(i, 2048);
                            else if (i < 1472) w = 1.f;
                            else if (i < 1600) w = sine_win((i - 1472) + 128, 256);
                            else w = 0.f;
                        } else if (seq == 3) {
                            // stop: time-reverse of start
                            if (i < 448) w = 0.f;
                            else if (i < 576) w = sine_win((i - 448), 256);
                            else if (i < 1024) w = 1.f;
                            else w = sine_win(i, 2048);
                        } else {
                            w = sine_win(i, 2048);
                        }
                        time[i] *= w;
                    }
                    for (int i = 0; i < 1024; ++i) {
                        const float v = time[i] + dec.overlap[s][i];
                        if (static_cast<hcpp::size_t>(i) < cap) {
                            float c = v;
                            if (c > 32000.f) c = 32000.f;
                            if (c < -32000.f) c = -32000.f;
                            pcm_out[info.channels == 2 ? i * 2 + s : i] =
                                static_cast<hcpp::i16>(c);
                        }
                        dec.overlap[s][i] = time[i + 1024];
                    }
                }
            }
            nch += slots;
        }

        (void)unsupported;
        return nch == 0 ? 0 : 1024;
    }

    bool aac_selftest() noexcept {
        // structural test: hand-built adts header parse roundtrip
        hcpp::u8 hdr[7] = {0xFF, 0xF1, 0x50, 0x80, 0x02, 0x1F, 0xFC};
        AacFrameInfo info;
        const hcpp::size_t n = aac_parse_adts(hdr, sizeof(hdr), info);
        const bool ok = info.valid && n == 7 && info.channels == 2 &&
                        info.sample_index == 4;
        serial::write(ok ? "aac selftest=ok\r\n" : "aac selftest=fail\r\n");
        return ok;
    }
}
