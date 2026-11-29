#pragma once

#include "hcpp/types.hpp"
#include "kernel/hxrt/appctx.h"
#include "kernel/hxrt/hxer.h"

namespace hype::hxrt {

    constexpr hcpp::u32 hxrt_max_apps = 32;

    bool hxrt_register(const HxerHeader* header) noexcept;
    const HxerHeader* hxrt_find(const char* name) noexcept;
    const HxerHeader* const* hxrt_list() noexcept;
    hcpp::u32 hxrt_count() noexcept;
    bool hxrt_unregister(const char* name) noexcept;
    bool hxrt_exec(const char* name, AppCtx& ctx) noexcept;
    bool hxrt_is_system(hcpp::u32 index) noexcept;
    // File association helpers (issue wave-A): assoc_path joins dir+name
    // into out; assoc_launch opens the file in the app bound to its
    // extension (.hxer launches the app, audio -> AudioPlayer, text and
    // unknown -> HxEdit). Returns false when nothing handles it.
    void assoc_path(char* out, hcpp::u32 cap, const char* dir,
                    const char* name) noexcept;
    bool assoc_launch(const char* full_path, const char* name) noexcept;

    bool hxrt_selftest() noexcept;
    void hxrt_boot() noexcept;

}
