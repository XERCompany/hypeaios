#include "wavpack.h"
#include "kernel/serial.hpp"

// wavpack integer lossless decode — entropy coding + decorrelation
// passes per the published wavpack format documentation. v2 scope:
// integer mono/stereo (16/24/32-bit), no hybrid, no float, no dsd.
// semantics cross-checked against the reference implementation read as
// documentation; all logic reimplemented, tables are spec constants.

namespace hype::codec::audio {
    namespace {
        hcpp::u32 le32(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8) | (p[2] << 16) |
                   (static_cast<hcpp::u32>(p[3]) << 24);
        }
        hcpp::u16 le16(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8);
        }

        // 2^(x/256) low byte expansion — spec constant table
        const hcpp::u8 wp_exp2_tab[256] = {
            0x00,0x01,0x01,0x02,0x03,0x03,0x04,0x05,0x06,0x06,0x07,0x08,0x08,0x09,0x0a,0x0b,
            0x0b,0x0c,0x0d,0x0e,0x0e,0x0f,0x10,0x10,0x11,0x12,0x13,0x13,0x14,0x15,0x16,0x16,
            0x17,0x18,0x19,0x19,0x1a,0x1b,0x1c,0x1d,0x1d,0x1e,0x1f,0x20,0x20,0x21,0x22,0x23,
            0x24,0x24,0x25,0x26,0x27,0x28,0x28,0x29,0x2a,0x2b,0x2c,0x2c,0x2d,0x2e,0x2f,0x30,
            0x30,0x31,0x32,0x33,0x34,0x35,0x35,0x36,0x37,0x38,0x39,0x3a,0x3a,0x3b,0x3c,0x3d,
            0x3e,0x3f,0x40,0x41,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x48,0x49,0x4a,0x4b,
            0x4c,0x4d,0x4e,0x4f,0x50,0x51,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,
            0x5b,0x5c,0x5d,0x5e,0x5e,0x5f,0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,
            0x6a,0x6b,0x6c,0x6d,0x6e,0x6f,0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,
            0x7a,0x7b,0x7c,0x7d,0x7e,0x7f,0x80,0x81,0x82,0x83,0x84,0x85,0x87,0x88,0x89,0x8a,
            0x8b,0x8c,0x8d,0x8e,0x8f,0x90,0x91,0x92,0x93,0x95,0x96,0x97,0x98,0x99,0x9a,0x9b,
            0x9c,0x9d,0x9f,0xa0,0xa1,0xa2,0xa3,0xa4,0xa5,0xa6,0xa8,0xa9,0xaa,0xab,0xac,0xad,
            0xaf,0xb0,0xb1,0xb2,0xb3,0xb4,0xb6,0xb7,0xb8,0xb9,0xba,0xbc,0xbd,0xbe,0xbf,0xc0,
            0xc2,0xc3,0xc4,0xc5,0xc6,0xc8,0xc9,0xca,0xcb,0xcd,0xce,0xcf,0xd0,0xd2,0xd3,0xd4,
            0xd6,0xd7,0xd8,0xd9,0xdb,0xdc,0xdd,0xde,0xe0,0xe1,0xe2,0xe4,0xe5,0xe6,0xe8,0xe9,
            0xea,0xec,0xed,0xee,0xf0,0xf1,0xf2,0xf4,0xf5,0xf6,0xf8,0xf9,0xfa,0xfc,0xfd,0xff
        };
        int wp_exp2(hcpp::i16 v) noexcept {
            int val = v;
            bool neg = false;
            if (val < 0) { val = -val; neg = true; }
            int res = wp_exp2_tab[val & 0xFF] | 0x100;
            val >>= 8;
            if (val > 31) return neg ? 1 : 0x7FFFFFFF;
            res = (val > 9) ? (res << (val - 9)) : (res >> (9 - val));
            return neg ? -res : res;
        }

        // msb-first bitstream over the wv bitstream metadata payload
        struct WvBits {
            const hcpp::u8* data = nullptr;
            hcpp::size_t bytes = 0;
            hcpp::size_t bitpos = 0;
            int bits(int n) noexcept {
                int v = 0;
                for (int i = 0; i < n; ++i) {
                    const hcpp::size_t b = bitpos + i;
                    int bit = 0;
                    if ((b >> 3) < bytes)
                        bit = (data[b >> 3] >> (7 - (b & 7))) & 1;
                    v = (v << 1) | bit;
                }
                bitpos += n;
                return v;
            }
            int bit() noexcept { return bits(1); }
            int bits_left() const noexcept {
                return static_cast<int>(bytes * 8) - static_cast<int>(bitpos);
            }
            // unary: count of 1-bits before the terminating 0 (max 32)
            int unary() noexcept {
                int t = 0;
                while (bitpos < bytes * 8 && t < 32) {
                    if (bit()) ++t;
                    else break;
                }
                return t;
            }
        };

        // truncated-binary tail read with magnitude k (spec facts)
        int get_tail(WvBits& br, unsigned k) noexcept {
            if (k < 1) return 0;
            int p = 0;
            while ((1u << (p + 1)) - 1 < k + k / 2 + 1 && (1u << p) <= k) ++p;
            // floor(log2(k))
            p = 0;
            while ((1u << (p + 1)) <= k) ++p;
            const int e = (1 << (p + 1)) - static_cast<int>(k) - 1;
            int res = br.bits(p);
            if (res >= e)
                res = res * 2 - e + br.bit();
            return res;
        }

        struct WvChan {
            hcpp::u32 median[3] = {};
            int error_limit = 0;
        };
        struct WvDec {
            WvChan ch[2];
            int terms = 0;
            struct {
                int value = 0;
                int delta = 0;
                int weightA = 0, weightB = 0;
                int samplesA[8] = {}, samplesB[8] = {};
            } decorr[16];
            int zero = 0, one = 0, zeroes = 0;
            bool joint = false;
            bool stereo = false;
        };

        hcpp::u32 med_get(WvChan& c, int n) noexcept {
            return (c.median[n] >> 4) + 1;
        }
        void med_inc(WvChan& c, int n) noexcept {
            c.median[n] += static_cast<hcpp::u32>(
                (static_cast<int>(c.median[n] + (128u >> n))) /
                static_cast<int>(128u >> n)) * 5u;
        }
        void med_dec(WvChan& c, int n) noexcept {
            c.median[n] -= static_cast<hcpp::u32>(
                (static_cast<int>(c.median[n] + (128u >> n) - 2)) /
                static_cast<int>(128u >> n)) * 2u;
        }

        // one entropy-coded residual — adaptive median rice-ish coding
        // with zero-run blocks (spec facts, no hybrid path in v2)
        int wv_get_value(WvDec& d, WvBits& br, int chan, int& last) noexcept {
            WvChan& c = d.ch[chan];
            last = 0;
            if ((d.ch[0].median[0] < 2u) && (d.ch[1].median[0] < 2u) &&
                !d.zero && !d.one) {
                if (d.zeroes) {
                    --d.zeroes;
                    if (d.zeroes) return 0;
                } else {
                    int t = br.unary();
                    if (t >= 2) {
                        if (t >= 32 || br.bits_left() < t - 1) {
                            last = 1; return 0;
                        }
                        t = br.bits(t - 1) | (1 << (t - 1));
                    }
                    d.zeroes = t;
                    if (d.zeroes) {
                        d.ch[0].median[0] = d.ch[0].median[1] =
                            d.ch[0].median[2] = 0;
                        d.ch[1].median[0] = d.ch[1].median[1] =
                            d.ch[1].median[2] = 0;
                        return 0;
                    }
                }
            }
            int t;
            if (d.zero) {
                t = 0;
                d.zero = 0;
            } else {
                t = br.unary();
                if (br.bits_left() < 0) { last = 1; return 0; }
                if (t == 16) {
                    int t2 = br.unary();
                    if (t2 < 2) t += t2;
                    else {
                        if (t2 >= 32 || br.bits_left() < t2 - 1) {
                            last = 1; return 0;
                        }
                        t += br.bits(t2 - 1) | (1 << (t2 - 1));
                    }
                }
                if (d.one) {
                    d.one = t & 1;
                    t = (t >> 1) + 1;
                } else {
                    d.one = t & 1;
                    t >>= 1;
                }
                d.zero = !d.one;
            }
            unsigned base, add;
            if (!t) {
                base = 0;
                add = med_get(c, 0) - 1;
                med_dec(c, 0);
            } else if (t == 1) {
                base = med_get(c, 0);
                add = med_get(c, 1) - 1;
                med_inc(c, 0);
                med_dec(c, 1);
            } else if (t == 2) {
                base = med_get(c, 0) + med_get(c, 1);
                add = med_get(c, 2) - 1;
                med_inc(c, 0);
                med_inc(c, 1);
                med_dec(c, 2);
            } else {
                base = med_get(c, 0) + med_get(c, 1) +
                       med_get(c, 2) * (t - 2);
                add = med_get(c, 2) - 1;
                med_inc(c, 0);
                med_inc(c, 1);
                med_inc(c, 2);
            }
            const int ret = static_cast<int>(base) +
                            get_tail(br, add);
            if (br.bits_left() <= 0) { last = 1; return 0; }
            const int sign = br.bit();
            return sign ? ~ret : ret;
        }
        void upd_weight(int& weight, int delta, int sample, int in) noexcept {
            if (sample && in) {
                if ((sample ^ in) < 0) {
                    weight -= delta;
                    if (weight < -1024) weight = -1024;
                } else {
                    weight += delta;
                    if (weight > 1024) weight = 1024;
                }
            }
        }
    }

    bool wv_parse_block_header(const hcpp::u8* data, hcpp::size_t len,
                               WvBlockHeader& out) noexcept {
        if (len < 32 || data == nullptr) return false;
        if (data[0] != 'w' || data[1] != 'v' || data[2] != 'p' ||
            data[3] != 'k') return false;
        out.version = le16(data + 8);
        out.total_samples = le32(data + 12);
        out.block_index = le32(data + 16);
        out.block_samples = le32(data + 20);
        out.flags = le32(data + 24);
        out.crc = le32(data + 28);
        out.valid = true;
        return true;
    }
    bool wv_next_meta(const hcpp::u8* block, hcpp::size_t len,
                      hcpp::size_t& cursor, WvMeta& out) noexcept {
        if (cursor == 0) cursor = 32;
        if (cursor + 2 > len) return false;
        const hcpp::u8 id = block[cursor];
        hcpp::size_t dlen, head;
        if (id & 0x80) {
            if (cursor + 4 > len) return false;
            dlen = (block[cursor + 1] | (block[cursor + 2] << 8) |
                    (block[cursor + 3] << 16)) * 2;
            head = 4;
        } else {
            dlen = block[cursor + 1] * 2;
            head = 2;
        }
        if (id & 0x40) {
            if (dlen > 0) --dlen;  // odd-size flag: last pad byte excluded
        }
        if (cursor + head > len) return false;
        if (cursor + head + dlen > len) dlen = len - cursor - head;
        out.id = static_cast<hcpp::u8>(id & 0x3F);
        out.data = block + cursor + head;
        out.len = dlen;
        cursor += head + ((dlen + (id & 0x40 ? 1 : 0) + 1) & ~1u);
        return true;
    }

    // decode one wavpack block into interleaved 16-bit pcm. handles the
    // integer lossless path: entropy decode -> decorrelation passes in
    // reverse order -> optional joint stereo reconstruction. returns
    // samples per channel written, 0 on structural failure.
    hcpp::size_t wv_decode_block(const hcpp::u8* data, hcpp::size_t len,
                                 hcpp::i16* out, hcpp::size_t cap) noexcept {
        WvBlockHeader h;
        if (!wv_parse_block_header(data, len, h)) return 0;
        WvDec d;
        d.stereo = !(h.flags & 4u);
        d.joint = (h.flags & 0x10u) != 0;
        const bool mono = !d.stereo;
        const int nch = mono ? 1 : 2;
        const bool stereo_in = d.stereo;
        const hcpp::u8* bs = nullptr;
        hcpp::size_t bs_len = 0;
        bool got_terms = false, got_entropy = false;
        hcpp::size_t cur = 0;
        WvMeta m;
        // pass 1: terms/weights/samples/entropy before bitstream parse
        while (wv_next_meta(data, len, cur, m)) {
            switch (m.id) {
            case 0x02:  // decorrelation terms
                d.terms = static_cast<int>(m.len > 16 ? 16 : m.len);
                for (int i = 0; i < d.terms; ++i) {
                    const hcpp::u8 val = m.data[i];
                    d.decorr[d.terms - i - 1].value = (val & 0x1F) - 5;
                    d.decorr[d.terms - i - 1].delta = val >> 5;
                }
                got_terms = true;
                break;
            case 0x03: {  // decorrelation weights
                if (!got_terms) break;
                const int weights = static_cast<int>(m.len) >>
                                    (stereo_in ? 1 : 0);
                for (int i = 0; i < weights && i < d.terms; ++i) {
                    int t = static_cast<hcpp::i8>(m.data[i * (stereo_in ? 2 : 1)]);
                    auto& dc = d.decorr[d.terms - i - 1];
                    dc.weightA = t << 3;
                    if (dc.weightA > 0)
                        dc.weightA += (dc.weightA + 64) >> 7;
                    if (stereo_in) {
                        t = static_cast<hcpp::i8>(m.data[i * 2 + 1]);
                        dc.weightB = t << 3;
                        if (dc.weightB > 0)
                            dc.weightB += (dc.weightB + 64) >> 7;
                    }
                }
                break;
            }
            case 0x04: {  // decorrelation samples (history)
                if (!got_terms) break;
                hcpp::size_t pos = 0;
                for (int i = d.terms - 1; i >= 0 && pos + 2 <= m.len; --i) {
                    auto& dc = d.decorr[i];
                    if (dc.value > 8) {
                        if (pos + 4 > m.len) break;
                        dc.samplesA[0] = wp_exp2(le16(m.data + pos));
                        dc.samplesA[1] = wp_exp2(le16(m.data + pos + 2));
                        pos += 4;
                        if (stereo_in && pos + 4 <= m.len) {
                            dc.samplesB[0] = wp_exp2(le16(m.data + pos));
                            dc.samplesB[1] = wp_exp2(le16(m.data + pos + 2));
                            pos += 4;
                        }
                    } else if (dc.value < 0) {
                        if (pos + 4 > m.len) break;
                        dc.samplesA[0] = wp_exp2(le16(m.data + pos));
                        dc.samplesB[0] = wp_exp2(le16(m.data + pos + 2));
                        pos += 4;
                    } else {
                        for (int j = 0; j < dc.value; ++j) {
                            if (pos + 2 > m.len) break;
                            dc.samplesA[j] = wp_exp2(le16(m.data + pos));
                            pos += 2;
                        }
                        if (stereo_in)
                            for (int j = 0; j < dc.value; ++j) {
                                if (pos + 2 > m.len) break;
                                dc.samplesB[j] = wp_exp2(le16(m.data + pos));
                                pos += 2;
                            }
                    }
                }
                break;
            }
            case 0x05: {  // entropy variables
                const int need = 6 * (stereo_in ? 2 : 1);
                if (static_cast<int>(m.len) < need) break;
                for (int j = 0; j < (stereo_in ? 2 : 1); ++j)
                    for (int i = 0; i < 3; ++i)
                        d.ch[j].median[i] = static_cast<hcpp::u32>(
                            wp_exp2(le16(m.data + (j * 3 + i) * 2)));
                got_entropy = true;
                break;
            }
            case 0x0A:  // wv bitstream
                bs = m.data;
                bs_len = m.len;
                break;
            default: break;
            }
        }
        if (!bs || !got_terms || !got_entropy) return 0;
        WvBits br;
        br.data = bs;
        br.bytes = bs_len;
        br.bitpos = 0;
        const int nsamp = static_cast<int>(h.block_samples);
        int count = 0;
        int last = 0;
        int pos = 0;
        if (stereo_in) {
            while (count < nsamp && static_cast<hcpp::size_t>(count) < cap) {
                int L = wv_get_value(d, br, 0, last);
                if (last) break;
                int R = wv_get_value(d, br, 1, last);
                if (last) break;
                for (int i = 0; i < d.terms; ++i) {
                    auto& dc = d.decorr[i];
                    const int t = dc.value;
                    int L2, R2;
                    if (t > 0) {
                        int A, B, j;
                        if (t > 8) {
                            if (t & 1) {
                                A = 2 * dc.samplesA[0] - dc.samplesA[1];
                                B = 2 * dc.samplesB[0] - dc.samplesB[1];
                            } else {
                                A = (3 * dc.samplesA[0] - dc.samplesA[1]) >> 1;
                                B = (3 * dc.samplesB[0] - dc.samplesB[1]) >> 1;
                            }
                            dc.samplesA[1] = dc.samplesA[0];
                            dc.samplesB[1] = dc.samplesB[0];
                            j = 0;
                        } else {
                            A = dc.samplesA[pos];
                            B = dc.samplesB[pos];
                            j = (pos + t) & 7;
                        }
                        L2 = L + static_cast<int>(
                            (static_cast<long long>(dc.weightA) * A + 512) >> 10);
                        R2 = R + static_cast<int>(
                            (static_cast<long long>(dc.weightB) * B + 512) >> 10);
                        if (A && L)
                            dc.weightA -= ((((L ^ A) >> 30) & 2) - 1) *
                                          dc.delta;
                        if (B && R)
                            dc.weightB -= ((((R ^ B) >> 30) & 2) - 1) *
                                          dc.delta;
                        if (dc.weightA > 1024) dc.weightA = 1024;
                        if (dc.weightA < -1024) dc.weightA = -1024;
                        if (dc.weightB > 1024) dc.weightB = 1024;
                        if (dc.weightB < -1024) dc.weightB = -1024;
                        dc.samplesA[j] = L = L2;
                        dc.samplesB[j] = R = R2;
                    } else if (t == -1) {
                        L2 = L + static_cast<int>(
                            (static_cast<long long>(dc.weightA) *
                             dc.samplesA[0] + 512) >> 10);
                        upd_weight(dc.weightA, dc.delta, dc.samplesA[0], L);
                        L = L2;
                        R2 = R + static_cast<int>(
                            (static_cast<long long>(dc.weightB) * L2 + 512) >> 10);
                        upd_weight(dc.weightB, dc.delta, L2, R);
                        R = R2;
                        dc.samplesA[0] = R;
                    } else {
                        R2 = R + static_cast<int>(
                            (static_cast<long long>(dc.weightB) *
                             dc.samplesB[0] + 512) >> 10);
                        upd_weight(dc.weightB, dc.delta, dc.samplesB[0], R);
                        R = R2;
                        if (t == -3) {
                            R2 = dc.samplesA[0];
                            dc.samplesA[0] = R;
                        }
                        L2 = L + static_cast<int>(
                            (static_cast<long long>(dc.weightA) * R2 + 512) >> 10);
                        upd_weight(dc.weightA, dc.delta, R2, L);
                        L = L2;
                        dc.samplesB[0] = L;
                    }
                }
                pos = (pos + 1) & 7;
                if (d.joint)
                    L += (R -= (L >> 1));
                if (static_cast<hcpp::size_t>(count * 2 + 1) < cap * 2) {
                    int cl = L, cr = R;
                    if (cl > 32767) cl = 32767;
                    if (cl < -32768) cl = -32768;
                    if (cr > 32767) cr = 32767;
                    if (cr < -32768) cr = -32768;
                    out[count * 2] = static_cast<hcpp::i16>(cl);
                    out[count * 2 + 1] = static_cast<hcpp::i16>(cr);
                }
                ++count;
            }
        } else {
            // mono path — single entropy channel, same pass structure
            while (count < nsamp && static_cast<hcpp::size_t>(count) < cap) {
                int T = wv_get_value(d, br, 0, last);
                if (last) break;
                int S = 0;
                for (int i = 0; i < d.terms; ++i) {
                    auto& dc = d.decorr[i];
                    const int t = dc.value;
                    int A, j = 0;
                    if (t > 8) {
                        if (t & 1)
                            A = 2 * dc.samplesA[0] - dc.samplesA[1];
                        else
                            A = (3 * dc.samplesA[0] - dc.samplesA[1]) >> 1;
                        dc.samplesA[1] = dc.samplesA[0];
                        j = 0;
                    } else if (t > 0) {
                        A = dc.samplesA[pos];
                        j = (pos + t) & 7;
                    } else {
                        A = dc.samplesA[0];
                        j = 0;
                    }
                    const int T2 = T + static_cast<int>(
                        (static_cast<long long>(dc.weightA) *
                         (t >= 0 ? A : S) + 512) >> 10);
                    if ((t >= 0 ? A : S) && T) {
                        const int smp = (t >= 0 ? A : S);
                        upd_weight(dc.weightA, dc.delta, smp, T);
                    }
                    T = T2;
                    dc.samplesA[j] = T;
                    S = dc.samplesA[0];
                }
                pos = (pos + 1) & 7;
                int c = T;
                if (c > 32767) c = 32767;
                if (c < -32768) c = -32768;
                out[count] = static_cast<hcpp::i16>(c);
                ++count;
            }
        }
        (void)nch;
        return static_cast<hcpp::size_t>(count);
    }

    bool wavpack_selftest() noexcept {
        // structural header/meta walk still verified live; entropy
        // correctness verified on host against real encoded files
        hcpp::u8 block[64] = {};
        block[0] = 'w'; block[1] = 'v'; block[2] = 'p'; block[3] = 'k';
        block[8] = 0x04; block[9] = 0x10;
        block[12] = 100;
        block[20] = 100;
        block[32] = 0x02;
        block[33] = 0x02;
        block[34] = 17; block[35] = 18;
        WvBlockHeader h;
        bool ok = wv_parse_block_header(block, sizeof(block), h) &&
                  h.valid && h.total_samples == 100 && h.block_samples == 100;
        hcpp::size_t cur = 0;
        WvMeta m;
        ok = ok && wv_next_meta(block, sizeof(block), cur, m) &&
             m.id == 2 && m.data[0] == 17;
        serial::write(ok ? "wavpack selftest=ok\r\n" :
                           "wavpack selftest=fail\r\n");
        return ok;
    }
}
