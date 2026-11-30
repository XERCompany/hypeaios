#pragma once

#include "kernel/codecapps/codec.h"

namespace hype::codec {
    // adts stream -> pcm through the aac-lc decoder (aac.cc). the
    // wrapper walks consecutive adts frames like the mp3 path does:
    // per-frame decode into a scratch buffer, accumulate into the
    // arena-backed PcmBuf, consistent-rate frames only.
    CodecStatus audio_aac_decode(const hcpp::u8* input,
                                 hcpp::size_t input_size, void* output,
                                 Arena& arena) noexcept;
    CodecStatus audio_aac_encode(const void* input, hcpp::u8* output,
                                 hcpp::size_t output_cap,
                                 hcpp::size_t& written,
                                 Arena& arena) noexcept;
}
