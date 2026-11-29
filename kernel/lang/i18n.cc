#include "kernel/lang/i18n.h"

#include "kernel/cfg/settings.h"
#include "kernel/lang/i18nchange.h"
#include "kernel/lang/i18ndatabase.h"
#include "kernel/lang/i18nparser.h"

namespace hype::lang {

    // bridge to the change module's internal state
    LangId i18n_active_impl() noexcept;

    void i18n_initialize() noexcept {
        // adopt the persisted OOBE language if present
        const char* lang = cfg::settings_get("oobe.lang");
        if (lang != nullptr) {
            const LangId id = i18n_resolve(lang);
            // apply without re-persisting on boot
            i18n_set_active(id);
        }
    }

    LangId i18n_active() noexcept {
        return i18n_active_impl();
    }

    const char* i18n_lang_name(LangId id) noexcept {
        switch (id) {
            case LangId::Russian: return "Русский";
            case LangId::German: return "Deutsch";
            case LangId::French: return "Français";
            case LangId::Spanish: return "Español";
            case LangId::Portuguese: return "Português";
            case LangId::English:
            default: return "English";
        }
    }

    const char* i18n_text_in(LangId lang, Msg id) noexcept {
        const hcpp::u16 idx = static_cast<hcpp::u16>(id);
        if (idx >= static_cast<hcpp::u16>(Msg::Count)) return "";
        const char* ov = i18n_overlay_get(lang, id);
        if (ov != nullptr) return ov;
        const char* const* table = i18n_table_for(lang);
        const char* s = table[idx];
        if (s != nullptr) return s;
        // english fallback
        s = i18n_table_en[idx];
        return s != nullptr ? s : "";
    }

    const char* i18n_text(Msg id) noexcept {
        return i18n_text_in(i18n_active(), id);
    }
}
