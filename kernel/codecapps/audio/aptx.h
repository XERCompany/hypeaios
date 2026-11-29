#pragma once

#include "hcpp/types.hpp"

namespace hype::codec::audio {

    // aptX decoder skeleton (classic aptX, 4 subbands ADPCM, 4:1
    // compression of 16-bit pcm). PROPRIETARY codec family — the
    // exact quantization tables are Qualcomm intellectual property
    // and are NOT redistributable; this implementation provides the
    // frame/bitstream structure, the qmf analysis/synthesis framework
    // and the adpcm decode chain shape, with the proprietary table
    // slots isolated in aptx_tables.inc for platforms that license
    // them. documented honestly per the plan's licensing note.
    //
    // frame format facts (public literature): 4 bytes encode 4 stereo
    // sample pairs per subband layout; sync nibble pattern 0x73ff
    // variants in aptx-hd. classic aptx packs samples msb-first in
    // subband order ll lh hl hh per channel pair.
    struct AptxDecoder {
        // qmf filterbank delay state per channel
        float qmf_x[2][32];
        hcpp::size_t qmf_pos[2];
        bool initialized = false;
    };

    void aptx_init(AptxDecoder& dec) noexcept;

    // decode one 4-byte aptx word into 4 pcm sample pairs (interleaved
    // stereo out, 8 samples). returns samples per channel (4) or 0.
    // NOTE: without the licensed quantization tables this produces
    // structural output only — real decoding needs the tables.
    hcpp::size_t aptx_decode_word(AptxDecoder& dec, const hcpp::u8* frame,
                                  hcpp::i16* pcm_out) noexcept;

    bool aptx_selftest() noexcept;
}
