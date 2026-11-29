#pragma once

// Compile-time string tables for every supported language. Tables are
// plain arrays indexed by Msg — the parser can overlay user-supplied
// translations from storage at runtime.

#include "kernel/lang/i18n.h"

namespace hype::lang {

    // table[lang][msg] — nullptr means "fall back to English".
    extern const char* const i18n_table_en[];
    extern const char* const i18n_table_ru[];
    extern const char* const i18n_table_de[];
    extern const char* const i18n_table_fr[];
    extern const char* const i18n_table_es[];
    extern const char* const i18n_table_pt[];

    const char* const* i18n_table_for(LangId id) noexcept;
}
