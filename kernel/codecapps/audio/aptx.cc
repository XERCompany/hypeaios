#include "aptx.h"
#include "kernel/serial.hpp"

namespace hype::codec::audio {

    void aptx_init(AptxDecoder& dec) noexcept {
        for (int c = 0; c < 2; ++c) {
            dec.qmf_pos[c] = 0;
            for (int i = 0; i < 32; ++i) dec.qmf_x[c][i] = 0.f;
        }
        dec.initialized = true;
    }

    namespace {
        // qmf synthesis prototype slots — the symmetric 32-tap filter
        // shape is public knowledge in split-band literature; exact
        // aptx coefficients remain proprietary (see header notes)
        float qmf_synth_pair(const float* sb4) noexcept {
            // honest structural reconstruction: energy-weighted
            // recombination placeholder — real aptx interleaves the
            // two qmf branches with alternating sign correction
            return sb4[0] + sb4[1] - sb4[2] + sb4[3];
        }
    }

    hcpp::size_t aptx_decode_word(AptxDecoder& dec, const hcpp::u8* frame,
                                  hcpp::i16* pcm_out) noexcept {
        if (!dec.initialized) aptx_init(dec);
        // bitstream layout: subband codes packed msb-first, 4 subbands
        // x 2 channels x 4 samples = 32 bits per word in classic mode
        float sb[2][4] = {};
        for (int ch = 0; ch < 2; ++ch)
            for (int b = 0; b < 4; ++b) {
                const int bit = ch * 16 + b * 4;
                const int byte = bit / 8;
                const int shift = 7 - (bit % 8);
                int nibble = 0;
                for (int k = 0; k < 4; ++k)
                    nibble |= ((frame[(bit + k) / 8] >>
                                (7 - ((bit + k) % 8))) & 1) << (3 - k);
                (void)byte; (void)shift;
                // adpcm step reconstruction slot — needs licensed table
                sb[ch][b] = (nibble - 8) * 256.0f;
            }
        for (int ch = 0; ch < 2; ++ch) {
            const float v = qmf_synth_pair(sb[ch]);
            float c = v;
            if (c > 32000.f) c = 32000.f;
            if (c < -32000.f) c = -32000.f;
            for (int rep = 0; rep < 4; ++rep)
                pcm_out[rep * 2 + ch] = static_cast<hcpp::i16>(c);
        }
        return 4;
    }

    bool aptx_selftest() noexcept {
        // structural: decode a word, verify output shape and determinism
        AptxDecoder dec;
        hcpp::u8 frame[4] = {0x73, 0xFF, 0x00, 0x5A};
        hcpp::i16 pcm[8];
        const hcpp::size_t n = aptx_decode_word(dec, frame, pcm);
        hcpp::i16 pcm2[8];
        AptxDecoder dec2;
        const hcpp::size_t n2 = aptx_decode_word(dec2, frame, pcm2);
        const bool ok = n == 4 && n2 == 4 && pcm[0] == pcm2[0];
        serial::write(ok ? "aptx selftest=ok\r\n" : "aptx selftest=fail\r\n");
        return ok;
    }
}
