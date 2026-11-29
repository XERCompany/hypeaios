#pragma once

#include "hcpp/types.hpp"

// Serial dump report: emits the full machine state to the serial log in
// a stable, greppable layout. Runs entirely on caller-provided data;
// never allocates, never blocks.

namespace hype::outdump {

    // Full exception dump: vector, error, all gp registers, cr2 decode.
    void report_exception() noexcept;

    // Short panic(reason) dump when there is no exception frame.
    void report_plain() noexcept;

}
