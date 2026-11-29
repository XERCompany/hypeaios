#pragma once

#include "hcpp/types.hpp"

namespace hype::font {

    // Generated face-table row: one embedded TTF compressed with zlib.
    // Populated by tools/embed_ttf.py from every tools/fonts/ttf/*.ttf.
    struct EmbeddedTtfFace {
        const char* name;
        const hcpp::u8* zlib;
        hcpp::u32 zlib_size;
        hcpp::u32 raw_size;
    };

    extern const EmbeddedTtfFace ttf_faces[];
    extern const hcpp::u32 ttf_faces_count;

}  // namespace hype::font
