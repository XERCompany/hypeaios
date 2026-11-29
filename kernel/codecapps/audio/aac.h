#pragma once

#include "hcpp/types.hpp"

namespace hype::codec::audio {

    // AAC-LC decoder (ISO/IEC 14496-3) with ADTS framing — the codec
    // A2DP headsets negotiate after SBC. Decode chain: ADTS header ->
    // element syntax -> huffman spectral decode (spec tables in
    // aac_tables.inc) -> inverse quantization -> ms stereo -> imdct ->
    // overlap-add pcm.
    //
    // v1 scope (documented honestly): long windows (only_long) fully
    // decoded; eight_short/start/stop sequences parse but emit silence
    // with a gap note. tns/pulse ignored (lc encoders rarely use
    // pulse). mono + stereo cpe.
    struct AacFrameInfo {
        hcpp::u8 profile = 0;
        hcpp::u8 sample_index = 0;
        hcpp::u8 channels = 0;
        hcpp::u16 frame_length = 0;
        bool valid = false;
    };

    // parse adts fixed+variable header; returns bytes consumed (7 or 9)
    hcpp::size_t aac_parse_adts(const hcpp::u8* data, hcpp::size_t len,
                                AacFrameInfo& info) noexcept;

    struct AacDecoder {
        // overlap-add history per channel (1024 samples of the imdct
        // tail carried into the next frame)
        float overlap[2][1024];
        hcpp::u8 channels = 2;
        bool initialized = false;
        hcpp::u32 sample_rate = 44100;
    };

    void aac_init(AacDecoder& dec) noexcept;

    // decode one adts frame; pcm_out interleaved s16 stereo (or mono),
    // cap in samples per channel. returns samples written per channel
    // (0 on parse/decode failure).
    hcpp::size_t aac_decode_frame(AacDecoder& dec,
                                  const hcpp::u8* data, hcpp::size_t len,
                                  hcpp::i16* pcm_out, hcpp::size_t cap) noexcept;

    bool aac_selftest() noexcept;
}
