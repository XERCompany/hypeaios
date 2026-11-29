#pragma once

// Runtime translation overlay parser: reads simple line-based files
//   key=value
// where key is the numeric Msg id and value utf-8 text. Parsed entries
// override the compile-time table for the language they are loaded
// under (stored in a static arena — no allocation).

#include "kernel/lang/i18n.h"

namespace hype::lang {

    // Parse overlay text for a language. Returns the number of entries
    // applied. Lines starting with '#' are comments; malformed lines
    // are skipped honestly.
    hcpp::u32 i18n_parse_overlay(LangId lang, const char* text) noexcept;

    // Overlay lookup: nullptr when the id has no override.
    const char* i18n_overlay_get(LangId lang, Msg id) noexcept;
}
