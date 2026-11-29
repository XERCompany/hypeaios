#pragma once

// Language switching: resolves the OOBE/system language name to a
// LangId, applies it process-wide and persists the choice. Changing
// the language at runtime notifies listeners (UI repaint) through
// the callback registry.

#include "kernel/lang/i18n.h"

namespace hype::lang {

    // Map a display name ("Русский", "Deutsch", ...) or ISO-ish short
    // form ("en", "ru") to a LangId. Unknown names yield English.
    LangId i18n_resolve(const char* name) noexcept;

    // Switch the active language; persists to settings key oobe.lang
    // using the canonical display name. Returns false for unknown ids.
    bool i18n_set_active(LangId id) noexcept;

    // Listener hook for repaints — single slot, last registration wins
    // (boot code runs before any UI listener exists).
    using I18nListener = void (*)() noexcept;
    void i18n_on_change(I18nListener fn) noexcept;
}
