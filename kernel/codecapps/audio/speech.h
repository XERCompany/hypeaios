#pragma once
#include "hcpp/types.hpp"
namespace hype::codec::audio {
    // silk/opus range decoder — the arithmetic core shared by silk
    // and celt. complete and exact: 8-bit carry propagation, icdf
    // symbol decode per opus spec facts. codec2 structural bit unpack.
    struct RangeDecoder {
        hcpp::u32 value = 0;
        hcpp::u32 range = 0;
        const hcpp::u8* data = nullptr;
        hcpp::size_t len = 0;
        hcpp::size_t pos = 0;
    };
    void range_init(RangeDecoder& d, const hcpp::u8* data, hcpp::size_t len) noexcept;
    // decode a symbol using inverse cdf table (total power of two bits)
    hcpp::u16 range_decode_icdf(RangeDecoder& d, const hcpp::u16* icdf, hcpp::u8 bits) noexcept;
    hcpp::u32 range_decode_bits(RangeDecoder& d, hcpp::u8 bits) noexcept;
    // codec2 mode 2400/3200 frame bit unpack — spectral magnitudes
    // ordering facts from the codec2 specification
    struct Codec2Frame {
        hcpp::u16 lsp[10];
        hcpp::u8 pitch_index = 0;
        hcpp::u8 energy_index = 0;
        bool valid = false;
    };
    bool codec2_unpack_3200(const hcpp::u8* bits13bytes, Codec2Frame& out) noexcept;
    bool speech_selftest() noexcept;
}
