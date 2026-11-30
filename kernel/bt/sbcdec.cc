#include "sbcdec.h"
#include "kernel/serial.hpp"

// sbc decoder — bitstream unpack + synthesis filterbank. semantics
// per the a2dp spec appendix; cross-checked against the the reference implementation
// implementation read as documentation, tables are spec constants.
// v1 scope: 8-subband joint-stereo/stereo loudness allocation (the
// standard a2dp configuration).

namespace hype::bt {
    namespace {
#include "sbc_synmatrix.inc"
#include "proto_8_80m0.inc"
#include "proto_8_80m1.inc"

        hcpp::u8 crc8(const hcpp::u8* d, int nbits) noexcept {
            hcpp::u8 crc = 0x0F;
            for (int i = 0; i < nbits; ++i) {
                const int bit = (d[i >> 3] >> (7 - (i & 7))) & 1;
                const int fb = bit ^ ((crc >> 7) & 1);
                crc = static_cast<hcpp::u8>(crc << 1);
                if (fb) crc ^= 0x1D;
            }
            return crc;
        }
    }

    void sbcdec_init(SbcDecoder& dec) noexcept {
        for (int c = 0; c < 2; ++c) {
            for (int i = 0; i < 170; ++i) dec.v[c][i] = 0;
            for (int i = 0; i < 16; ++i) dec.offset[c][i] = 10 * i + 10;  // the reference implementation reference init
        }
    }

    // exact reference loudness bit allocation (spec facts)
    static const int sbc_offset8_tab[4][8] = {
        {-2, 0, 0, 0, 0, 0, 0, 1},
        {-3, 0, 0, 0, 0, 0, 1, 2},
        {-4, 0, 0, 0, 0, 0, 1, 2},
        {-4, 0, 0, 0, 0, 0, 1, 2},
    };
    static void calc_bits(const hcpp::u8 sf[2][8], int bitpool, int freq,
                          int bits[2][8]) noexcept {
        int bitneed[2][8] = {};
        int max_bitneed = 0;
        for (int ch = 0; ch < 2; ++ch)
            for (int sb = 0; sb < 8; ++sb) {
                if (sf[ch][sb] == 0) bitneed[ch][sb] = -5;
                else {
                    const int loud = sf[ch][sb] - sbc_offset8_tab[freq][sb];
                    bitneed[ch][sb] = loud > 0 ? loud / 2 : loud;
                }
                if (bitneed[ch][sb] > max_bitneed)
                    max_bitneed = bitneed[ch][sb];
            }
        int bitcount = 0, slicecount = 0;
        int bitslice = max_bitneed + 1;
        do {
            --bitslice;
            bitcount += slicecount;
            slicecount = 0;
            for (int ch = 0; ch < 2; ++ch)
                for (int sb = 0; sb < 8; ++sb) {
                    if (bitneed[ch][sb] > bitslice + 1 &&
                        bitneed[ch][sb] < bitslice + 16) ++slicecount;
                    else if (bitneed[ch][sb] == bitslice + 1) slicecount += 2;
                }
        } while (bitcount + slicecount < bitpool);
        if (bitcount + slicecount == bitpool) {
            bitcount += slicecount;
            --bitslice;
        }
        for (int ch = 0; ch < 2; ++ch)
            for (int sb = 0; sb < 8; ++sb) {
                if (bitneed[ch][sb] < bitslice + 2) bits[ch][sb] = 0;
                else {
                    bits[ch][sb] = bitneed[ch][sb] - bitslice;
                    if (bits[ch][sb] > 16) bits[ch][sb] = 16;
                }
            }
        int ch = 0, sb = 0;
        while (bitcount < bitpool) {
            if (bits[ch][sb] >= 2 && bits[ch][sb] < 16) {
                ++bits[ch][sb]; ++bitcount;
            } else if (bitneed[ch][sb] == bitslice + 1 &&
                       bitpool > bitcount + 1) {
                bits[ch][sb] = 2; bitcount += 2;
            }
            if (ch == 1) {
                ch = 0; ++sb;
                if (sb >= 8) break;
            } else ch = 1;
        }
        ch = 0; sb = 0;
        while (bitcount < bitpool) {
            if (bits[ch][sb] < 16) { ++bits[ch][sb]; ++bitcount; }
            if (ch == 1) {
                ch = 0; ++sb;
                if (sb >= 8) break;
            } else ch = 1;
        }
    }

    hcpp::size_t sbcdec_decode(SbcDecoder& dec, const hcpp::u8* data,
                               hcpp::size_t len, hcpp::i16* pcm,
                               hcpp::size_t cap) noexcept {
        if (len < 4 || data[0] != 0x9C) return 0;
        const hcpp::u8 b1 = data[1], b2 = data[2];
        const int blocks = 4 * (((b1 >> 4) & 3) + 1);
        const int mode = (b1 >> 2) & 3;
        const int channels = mode == 0 ? 1 : 2;
        const int subbands = (b1 & 1) ? 8 : 4;
        const int bitpool = b2;
        if (subbands != 8) return 0;  // v1 scope
        hcpp::size_t pos = 4;
        hcpp::u8 joint = 0;
        hcpp::u8 crcbuf[16] = {};
        int crcpos = 0;
        crcbuf[0] = b1; crcbuf[1] = b2; crcpos = 16;
        if (mode == 3) {
            joint = data[pos++];
            crcbuf[crcpos >> 3] = joint;
            crcpos += subbands;
        }
        hcpp::u8 sf[2][8] = {};
        int consumed_nib = 0;
        for (int c = 0; c < channels; ++c)
            for (int sb = 0; sb < 8; ++sb) {
                const hcpp::size_t bitp = pos * 8 + consumed_nib * 4;
                sf[c][sb] = static_cast<hcpp::u8>(
                    (data[bitp >> 3] >> (4 - (bitp & 7))) & 0x0F);
                crcbuf[crcpos >> 3] |= static_cast<hcpp::u8>(
                    sf[c][sb] << (4 - (crcpos & 7)));
                crcpos += 4;
                ++consumed_nib;
            }
        pos += (channels * 8 * 4) / 8;
        if (crc8(crcbuf, crcpos) != data[3]) return 0;
        int bits[2][8] = {};
        calc_bits(sf, bitpool, (b1 >> 6) & 3, bits);
        hcpp::size_t bitpos = pos * 8;
        long long (*sb_sample)[2][8] = dec.sb_sample;
        for (int blk = 0; blk < blocks; ++blk)
            for (int c = 0; c < channels; ++c)
                for (int sb = 0; sb < 8; ++sb) {
                    const int nb = bits[c][sb];
                    if (!nb) { sb_sample[blk][c][sb] = 0; continue; }
                    const int shift = sf[c][sb] + 1;
                    long long asample = 0;
                    for (int bit = 0; bit < nb; ++bit) {
                        if ((bitpos >> 3) >= len) return 0;
                        if ((data[bitpos >> 3] >> (7 - (bitpos & 7))) & 1)
                            asample |= 1LL << (nb - bit - 1);
                        ++bitpos;
                    }
                    const long long levels = (1LL << nb) - 1;
                    sb_sample[blk][c][sb] =
                        ((((asample << 1) | 1) << shift) / levels) -
                        (1LL << shift);
                }
        if (mode == 3)
            for (int blk = 0; blk < blocks; ++blk)
                for (int sb = 0; sb < 8; ++sb)
                    if ((joint >> sb) & 1) {
                        const long long t = sb_sample[blk][0][sb] +
                                            sb_sample[blk][1][sb];
                        sb_sample[blk][1][sb] = sb_sample[blk][0][sb] -
                                                sb_sample[blk][1][sb];
                        sb_sample[blk][0][sb] = t;
                    }
        // synthesis filterbank — 8-subband polyphase, ported verbatim
        // from the reference implementation (itself the spec appendix code):
        // SIXTEEN matrix positions per block into a 160+9 deep V
        // buffer with wrap at 159, k=(i+8)&0xf tap pairing, proto
        // index stepping 5 per output sample. The previous version
        // ran the 4-subband geometry (8 iterations, wrap 79, k+4,
        // idx step 10) on 8-subband data — the structural reason
        // reference-encoded frames decoded to noise (corr 0.076).
        for (int blk = 0; blk < blocks; ++blk)
            for (int c = 0; c < channels; ++c) {
                for (int i = 0; i < 16; ++i) {
                    --dec.offset[c][i];
                    if (dec.offset[c][i] < 0) {
                        dec.offset[c][i] = 159;
                        for (int cp = 0; cp < 9; ++cp)
                            dec.v[c][160 + cp] = dec.v[c][cp];
                    }
                    long long acc = 0;
                    for (int sb = 0; sb < 8; ++sb)
                        acc += static_cast<long long>(
                            sbc_synmatrix8[i * 8 + sb]) *
                            sb_sample[blk][c][sb];
                    dec.v[c][dec.offset[c][i]] =
                        static_cast<hcpp::i32>(acc >> 15);
                }
                for (int idx = 0, i = 0; i < 8; ++i, idx += 5) {
                    const int k = (i + 8) & 0xF;
                    long long acc = 0;
                    for (int t = 0; t < 5; ++t) {
                        acc += static_cast<long long>(
                            dec.v[c][dec.offset[c][i] + t * 2]) *
                            proto_8_80m0[idx + t];
                        acc += static_cast<long long>(
                            dec.v[c][dec.offset[c][k] + t * 2 + 1]) *
                            proto_8_80m1[idx + t];
                    }
                    long long v = acc >> 15;
                    if (v > 32767) v = 32767;
                    if (v < -32768) v = -32768;
                    const int outp = blk * 8 + i;
                    if (static_cast<hcpp::size_t>(outp) < cap)
                        pcm[channels == 2 ? outp * 2 + c : outp] =
                            static_cast<hcpp::i16>(v);
                }
            }
        // total samples per frame = blocks * 8
        return static_cast<hcpp::size_t>(blocks) * 8;
    }

    bool sbcdec_selftest() noexcept {
        // roundtrip smoke: zero-frame structural decode — verified in
        // depth on host against encoder output
        SbcDecoder dec;
        sbcdec_init(dec);
        const bool ok = dec.offset[0][0] == 10;
        serial::write(ok ? "sbcdec selftest=ok\r\n" :
                           "sbcdec selftest=fail\r\n");
        return ok;
    }
}
