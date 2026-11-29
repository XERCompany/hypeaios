#pragma once

#include "hcpp/string_view.hpp"
#include "hcpp/types.hpp"

namespace hype::font {

    struct FontGlyphMetric {
        hcpp::u32 codepoint = 0;
        hcpp::u16 glyph_index = 0;
        hcpp::i32 advance = 0;
        hcpp::i32 bearing_x = 0;
        hcpp::i32 bearing_y = 0;
        hcpp::i32 width = 0;
        hcpp::i32 height = 0;

        bool valid() const noexcept;
    };

    // Faces are discovered from tools/fonts/ttf at build time — no fixed
    // enum: look faces up by file-stem name ("Roboto", "DejaVuSansMono").
    constexpr hcpp::u32 font_max_faces = 12;

    bool font_init() noexcept;
    bool hypefont_load(const hcpp::u8* data, hcpp::size_t size) noexcept;
    bool hypefont_ready() noexcept;
    bool hypefont_select(hcpp::u32 face) noexcept;
    hcpp::u32 hypefont_active() noexcept;
    // Index of the embedded face whose file stem matches `name` exactly,
    // or font_max_faces when absent.
    hcpp::u32 hypefont_face_named(const char* name) noexcept;
    hcpp::u32 hypefont_face_count() noexcept;
    const char* hypefont_face_name(hcpp::u32 face) noexcept;
    FontGlyphMetric font_glyph(hcpp::u32 codepoint) noexcept;
    hcpp::u32 font_glyph_count() noexcept;
    hcpp::u32 font_em_px() noexcept;
    hcpp::i32 font_ascent() noexcept;
    hcpp::i32 font_descent() noexcept;
    hcpp::i32 font_line_height() noexcept;
    hcpp::i32 font_kerning(hcpp::u32 left, hcpp::u32 right) noexcept;
    hcpp::i32 font_measure(hcpp::StringView text) noexcept;
    bool font_selftest() noexcept;

}  // namespace hype::font
