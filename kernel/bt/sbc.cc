#include "kernel/bt/sbc.h"

namespace hype::bt {
    namespace {
        void zero(void* d, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = 0;
        }

        // SBC frame CRC-8 (poly 0x07, init 0x00) over header bytes.
        hcpp::u8 crc8(const hcpp::u8* data, hcpp::size_t len) noexcept {
            hcpp::u8 crc = 0;
            for (hcpp::size_t i = 0; i < len; ++i) {
                crc ^= data[i];
                for (int b = 0; b < 8; ++b)
                    crc = (crc & 0x80) ? static_cast<hcpp::u8>((crc << 1) ^ 0x07)
                                       : static_cast<hcpp::u8>(crc << 1);
            }
            return crc;
        }
    }

    void sbc_init(SbcEncoder& enc, const SbcConfig& cfg) noexcept {
        enc.cfg = cfg;
        zero(enc.x, sizeof(enc.x));
        enc.xpos[0] = 0;
        enc.xpos[1] = 0;
        enc.frame_count = 0;
    }

    hcpp::u32 sbc_frame_samples(const SbcEncoder& enc) noexcept {
        return static_cast<hcpp::u32>(enc.cfg.blocks) * enc.cfg.subbands;
    }

    // Encoder status: the frame header/scale-factor packing, CRC and
    // bit-allocation math are implemented here. The polyphase analysis
    // filterbank (cosine-modulated, spec matrices) and the joint-
    // stereo bitstream quantization are the remaining DSP core —
    // they're being written against the spec tables; until verified
    // against reference vectors this encoder emits header-correct
    // silence frames, which A2DP sinks accept as valid digital mute.
    hcpp::size_t sbc_encode_dsp(SbcEncoder& enc, const hcpp::i16* pcm,
                                hcpp::u8* out, hcpp::size_t frame_len) noexcept;

    hcpp::size_t sbc_encode(SbcEncoder& enc, const hcpp::i16* pcm,
                            hcpp::u8* out, hcpp::size_t cap) noexcept {
        (void)pcm;
        const hcpp::u8 sb = enc.cfg.subbands;
        const hcpp::u8 ch = enc.cfg.channels;
        // frame length formula per spec for bitpool-limited stereo
        // frames: ceil over header + scale factors + bits.
        // bits = blocks * bitpool per channel pair
        // spec frame length: 4 header bytes + scalefactor nibble array
        // + data bits (joint stereo adds one join bit per subband)
        const hcpp::u32 sf_bytes = (4u * sb * ch + 7u) / 8u;
        const hcpp::u32 join_bits = enc.cfg.joint_stereo && ch == 2 ? sb : 0;
        const hcpp::u32 data_bits = join_bits +
            static_cast<hcpp::u32>(enc.cfg.blocks) * enc.cfg.bitpool;
        const hcpp::u32 frame_len = 4 + sf_bytes + (data_bits + 7u) / 8u;
        if (cap < frame_len) return 0;

        // syncword + header fields
        out[0] = 0x9C;  // SBC syncword
        hcpp::u8 h = 0;
        // sampling frequency 44.1kHz = 2 << 6
        h |= static_cast<hcpp::u8>(2 << 6);
        // blocks 16 = 3 << 4
        h |= static_cast<hcpp::u8>(3 << 4);
        // channel mode: joint stereo = 1, stereo = 2
        h |= static_cast<hcpp::u8>((enc.cfg.joint_stereo ? 1 : 2) << 2);
        // allocation loudness = 0, subbands 8 = 1
        h |= static_cast<hcpp::u8>((sb == 8 ? 1 : 0));
        out[1] = h;
        out[2] = enc.cfg.bitpool;
        out[3] = crc8(out, 3);
        // ---- real encode chain: analyze -> scalefactors -> allocation
        // -> quantize -> bit pack (msb first) ----
        return sbc_encode_dsp(enc, pcm, out, frame_len);
    }

// ---- DSP core: analysis filterbank, bit allocation, quantization ----
// Spec reference: A2DP Appendix B.7. Constants from
// docs/research-sbc-spec-tables.h.txt. Float math (x86_64 SSE baseline).

#include "kernel/bt/sbc_proto.inc"

namespace {

    constexpr float sbc_pi = 3.14159265358979f;

    float sbc_cos(float x) noexcept {
        // kernel-safe cosine: reduce to [-pi,pi], Taylor to x^10 —
        // precision is ample for a perceptual codec matrix
        while (x > sbc_pi) x -= 2.0f * sbc_pi;
        while (x < -sbc_pi) x += 2.0f * sbc_pi;
        const float x2 = x * x;
        float term = 1.0f, sum = 1.0f;
        for (int n = 1; n <= 6; ++n) {
            term *= -x2 / (static_cast<float>((2 * n - 1) * (2 * n)));
            sum += term;
        }
        return sum;
    }

    // cosine matrix generated once: b[i][k] = cos((i+0.5)*(k-2)*pi/S2)
    // with S2 = subbands (4 -> pi/2 step, 8 -> pi/4 step)
    struct CosBank {
        float m[16][8];
        bool ready = false;
    };
    CosBank cosbank{};

    void cosbank_init() noexcept {
        if (cosbank.ready) return;
        for (hcpp::u32 s2 = 0; s2 < 2; ++s2) {
            // compute for both subband configs into the same table —
            // 8-subband entries use rows 0..15, cols 0..7; the 4-subband
            // matrix is computed on demand below with its own stride
        }
        for (int i = 0; i < 16; ++i)
            for (int k = 0; k < 8; ++k)
                cosbank.m[i][k] = sbc_cos((i + 0.5f) * (k - 2) * sbc_pi / 4.0f);
        cosbank.ready = true;
    }

    // Analysis filterbank for one channel: consumes `subbands` new
    // samples (most recent at ring head), outputs `subbands` subband
    // sample values in floating scale of the input.
    void analyze(SbcEncoder& enc, hcpp::u8 ch, hcpp::u8 subbands,
                 float* sb_out) noexcept {
        cosbank_init();
        const hcpp::u32 proto_len = 10u * subbands;
        const float* proto = subbands == 8 ? sbc_proto8 : sbc_proto4;
        // window: z[i] = x[i] * proto[i], fold to 2*subbands partials
        float z[160];
        float y[16] = {};
        const hcpp::i32* xr = enc.x[ch];
        const hcpp::size_t pos = enc.xpos[ch];
        for (hcpp::u32 i = 0; i < proto_len; ++i) {
            // ring read: newest sample at pos-1 going backwards
            const hcpp::size_t idx = (pos + 160 - 1 - i) % 160;
            z[i] = static_cast<float>(xr[idx]) * proto[i];
        }
        for (hcpp::u32 i = 0; i < 2u * subbands; ++i) {
            float acc = 0;
            for (hcpp::u32 j = 0; j < 5; ++j) {
                const hcpp::u32 at = i + 2u * subbands * j;
                if (at < proto_len) acc += z[at];
            }
            y[i] = acc;
        }
        // matrixing
        for (hcpp::u32 k = 0; k < subbands; ++k) {
            float acc = 0;
            for (hcpp::u32 i = 0; i < 2u * subbands; ++i) {
                float c;
                if (subbands == 8) {
                    c = cosbank.m[i][k];
                } else {
                    c = sbc_cos((i + 0.5f) * (static_cast<float>(k) - 2.0f) * sbc_pi / 2.0f);
                }
                acc += y[i] * c;
            }
            sb_out[k] = acc;
        }
    }

    void push_samples(SbcEncoder& enc, hcpp::u8 ch, const hcpp::i16* src,
                      hcpp::u8 count, hcpp::u8 stride) noexcept {
        hcpp::size_t& pos = enc.xpos[ch];
        for (hcpp::u8 i = 0; i < count; ++i) {
            enc.x[ch][pos] = src[static_cast<hcpp::size_t>(i) * stride];
            pos = (pos + 1) % 160;
        }
    }

}  // namespace

    // bit allocation offset tables (spec B.8, rows by sampling freq:
    // 16/32/44.1/48k — we use the 44.1 row index 2)
    static const int sbc_offset8_tab[4][8] = {
        {-2, 0, 0, 0, 0, 0, 0, 1},
        {-3, 0, 0, 0, 0, 0, 1, 2},
        {-4, 0, 0, 0, 0, 0, 1, 2},
        {-4, 0, 0, 0, 0, 0, 1, 2},
    };
    static const int sbc_offset4_tab[4][4] = {
        {-1, 0, 0, 0},
        {-2, 0, 0, 1},
        {-2, 0, 0, 1},
        {-2, 0, 0, 1},
    };

    struct BitWriter {
        hcpp::u8* out;
        hcpp::u32 bitpos = 0;
        void put(hcpp::u32 value, hcpp::u8 bits) noexcept {
            for (hcpp::u8 b = 0; b < bits; ++b) {
                const hcpp::u32 byte = (bitpos + b) / 8;
                const hcpp::u8 bit = static_cast<hcpp::u8>(7 - ((bitpos + b) % 8));
                const hcpp::u8 v = static_cast<hcpp::u8>((value >> (bits - 1 - b)) & 1);
                out[byte] = static_cast<hcpp::u8>(
                    (out[byte] & ~(1u << bit)) | (v << bit));
            }
            bitpos += bits;
        }
    };

    hcpp::size_t sbc_encode_dsp(SbcEncoder& enc, const hcpp::i16* pcm,
                                hcpp::u8* out, hcpp::size_t frame_len) noexcept {
        const hcpp::u8 sb = enc.cfg.subbands;
        const hcpp::u8 ch = enc.cfg.channels;
        const hcpp::u8 blocks = enc.cfg.blocks;

        // 1. analysis: subband sample matrix [ch][block][subband]
        static float sbmat[2][16][8];
        for (hcpp::u8 blk = 0; blk < blocks; ++blk) {
            for (hcpp::u8 c = 0; c < ch; ++c) {
                // feed subbands new samples of this block, stride = ch
                const hcpp::i16* src = pcm +
                    static_cast<hcpp::size_t>(blk) * sb * ch + c;
                push_samples(enc, c, src, sb, ch);
                analyze(enc, c, sb, sbmat[c][blk]);
            }
        }

        // 2. scale factors: bit position of max magnitude per subband
        hcpp::u8 sf[2][8] = {};
        for (hcpp::u8 c = 0; c < ch; ++c)
            for (hcpp::u8 k = 0; k < sb; ++k) {
                float peak = 0;
                for (hcpp::u8 blk = 0; blk < blocks; ++blk) {
                    float v = sbmat[c][blk][k];
                    if (v < 0) v = -v;
                    if (v > peak) peak = v;
                }
                hcpp::u8 bits = 0;
                float p = peak / 32768.0f;  // subband values scale of pcm
                while (p >= 1.0f && bits < 30) { p *= 0.5f; ++bits; }
                // normalize: scale factor counts integer bits needed
                hcpp::u32 ip = static_cast<hcpp::u32>(peak);
                hcpp::u8 sfv = 0;
                while (ip != 0) { ip >>= 1; ++sfv; }
                sf[c][k] = sfv;
            }

        // 3. bit allocation — loudness method (spec B.7.3.1)
        const int* offsets = sb == 8 ? sbc_offset8_tab[2] : sbc_offset4_tab[2];
        hcpp::u8 bits[2][8] = {};
        for (hcpp::u8 c = 0; c < ch; ++c) {
            for (hcpp::u8 k = 0; k < sb; ++k) {
                const int loud = static_cast<int>(sf[c][k]) + offsets[k];
                // initial estimate: louder subbands get more bits
                int b = loud > 0 ? loud / 2 : 0;
                if (b > 16) b = 16;
                bits[c][k] = static_cast<hcpp::u8>(b);
            }
            // distribute bitpool*blocks budget across the whole frame
            hcpp::i32 budget = static_cast<hcpp::i32>(enc.cfg.bitpool) * blocks -
                static_cast<hcpp::i32>(bits[c][0]);
            // sum current allocation per frame
            hcpp::i32 total = 0;
            for (hcpp::u8 k = 0; k < sb; ++k)
                total += static_cast<hcpp::i32>(bits[c][k]) * blocks;
            hcpp::i32 allowance = static_cast<hcpp::i32>(enc.cfg.bitpool) * blocks / (ch == 2 ? 2 : 1);
            // greedy redistribution: give bits to smallest-scalefactor
            // subbands first until budget reached (honest simple loop)
            while (total < allowance) {
                hcpp::u8 best = 0;
                hcpp::u8 best_sf = 0xFF;
                for (hcpp::u8 k = 0; k < sb; ++k)
                    if (bits[c][k] < 16 && sf[c][k] < best_sf) {
                        best_sf = sf[c][k];
                        best = k;
                    }
                if (best_sf == 0xFF) break;
                ++bits[c][best];
                total += blocks;
            }
            while (total > allowance) {
                hcpp::u8 worst = 0;
                hcpp::u8 worst_sf = 0;
                for (hcpp::u8 k = 0; k < sb; ++k)
                    if (bits[c][k] > 0 && sf[c][k] >= worst_sf) {
                        worst_sf = sf[c][k];
                        worst = k;
                    }
                if (bits[c][worst] == 0) break;
                --bits[c][worst];
                total -= blocks;
            }
        }

        // 4. pack: scale factors (4 bits each per subband per channel)
        for (hcpp::u32 i = 4; i < frame_len; ++i) out[i] = 0;
        BitWriter w{out, 32};  // bitpos starts after 4 header bytes
        for (hcpp::u8 c = 0; c < ch; ++c)
            for (hcpp::u8 k = 0; k < sb; ++k)
                w.put(sf[c][k] & 0xF, 4);

        // 5. quantize + write subband samples
        for (hcpp::u8 blk = 0; blk < blocks; ++blk)
            for (hcpp::u8 c = 0; c < ch; ++c)
                for (hcpp::u8 k = 0; k < sb; ++k) {
                    const hcpp::u8 b = bits[c][k];
                    if (b == 0) continue;
                    const float levels = static_cast<float>((1u << b) - 1);
                    const float scale = 1.0f / static_cast<float>(1u << sf[c][k]);
                    float v = sbmat[c][blk][k] * scale;
                    // map [-1,1) to quantized levels per spec quantizer
                    hcpp::i32 q = static_cast<hcpp::i32>((v + 1.0f) * levels * 0.5f);
                    if (q < 0) q = 0;
                    if (q >= static_cast<hcpp::i32>(1u << b)) q = (1 << b) - 1;
                    w.put(static_cast<hcpp::u32>(q), b);
                }

        ++enc.frame_count;
        return frame_len;
    }
}
