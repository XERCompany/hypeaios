#include "kernel/lang/i18nchange.h"

#include "kernel/cfg/settings.h"
#include "kernel/lang/i18nutils.h"

namespace hype::lang {
    namespace {
        LangId active = LangId::English;
        I18nListener listener = nullptr;

        const char* canonical_name(LangId id) noexcept {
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
    }

    LangId i18n_resolve(const char* name) noexcept {
        if (name == nullptr) return LangId::English;
        if (i18n_eq(name, "Русский") || i18n_eq(name, "ru")) return LangId::Russian;
        if (i18n_eq(name, "Deutsch") || i18n_eq(name, "de")) return LangId::German;
        if (i18n_eq(name, "Français") || i18n_eq(name, "fr")) return LangId::French;
        if (i18n_eq(name, "Español") || i18n_eq(name, "es")) return LangId::Spanish;
        if (i18n_eq(name, "Português") || i18n_eq(name, "pt")) return LangId::Portuguese;
        return LangId::English;
    }

    bool i18n_set_active(LangId id) noexcept {
        if (static_cast<hcpp::u8>(id) >= static_cast<hcpp::u8>(LangId::Count))
            return false;
        active = id;
        cfg::settings_set("oobe.lang", canonical_name(id));
        if (listener != nullptr) listener();
        return true;
    }

    void i18n_on_change(I18nListener fn) noexcept {
        listener = fn;
    }

    // internal accessor shared with i18n.cc through a small detail api
    LangId i18n_active_impl() noexcept {
        return active;
    }
}
