#pragma once

#include "kernel/time/rtc.h"
#include "hcpp/types.hpp"

namespace hype::time {

    // Timezone offset in minutes applied to the CMOS RTC wall clock
    // (hardware clock is treated as UTC — the x86 convention for
    // dual-boot-safe systems). Source: settings key "oobe.tzoffset"
    // written by the OOBE timezone step.
    hcpp::i32 tz_offset_minutes() noexcept;

    // Re-read the offset from settings (called after the OOBE step
    // persists the choice).
    void tz_apply_settings() noexcept;

    // rtc_now + timezone offset with correct day/month/year rollover.
    bool rtc_now_local(RtcTime& out) noexcept;

    bool tz_selftest() noexcept;
}
