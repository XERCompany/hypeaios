#pragma once

// HypeAI internationalization core: string-table lookups keyed by
// numeric ids, plural-aware, zero-allocation (tables are compile-time
// or parsed into static arena). The active language comes from the
// OOBE persist key "oobe.lang" via i18nchange.

#include "hcpp/types.hpp"

namespace hype::lang {

    enum class LangId : hcpp::u8 {
        English = 0,
        Russian,
        German,
        French,
        Spanish,
        Portuguese,
        Count,
    };

    // Well-known message ids — extend as the UI grows. Boot/splash/
    // OOBE/greeter strings migrate here from scattered literals.
    enum class Msg : hcpp::u16 {
        BootTip1 = 0,
        BootTip2,
        BootTip3,
        BootTip4,
        BootTip5,
        BootTip6,
        BootTip7,
        BootTip8,
        OobeNext,
        OobeBack,
        OobeFinish,
        OobeSkip,
        OobeSetupStep,
        OobeTitleLang,
        OobeTitleTz,
        OobeTitleAudio,
        OobeTitleNet,
        OobeTitleBtScan,
        OobeTitleWifiScan,
        OobeTitleUser,
        OobeTitleVpn,
        OobeTitleIdentity,
        OobeUserPlaceholder,
        OobeSecretPlaceholder,
        OobeHostPlaceholder,
        OobeDomainPlaceholder,
        OobeGeoPlaceholder,
        OobeVpnPlaceholder,
        OobeScanning,
        OobeNoDevices,
        OobeSelectDevice,
        OobeSelectNetwork,
        GreeterSignIn,
        GreeterPinPlaceholder,
        GreeterUserLabel,
        GreeterMethodPin,
        GreeterMethodPassword,
        GreeterMethodNone,
        ShutdownRestart,
        ShutdownPowerOff,
        Count,
    };

    void i18n_initialize() noexcept;

    LangId i18n_active() noexcept;
    const char* i18n_lang_name(LangId id) noexcept;

    // Lookup with English fallback when the active table lacks the id.
    const char* i18n_text(Msg id) noexcept;
    const char* i18n_text_in(LangId lang, Msg id) noexcept;
}
