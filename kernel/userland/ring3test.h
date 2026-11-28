#pragma once

#include "hcpp/types.hpp"

namespace hype::userland {

    // First ring3 proof-of-execution. Installs the proprietary HypeAI
    // service gate (int 0xF0, channel ABI — deliberately not a syscall),
    // maps a tiny user code/stack/shared-memory triple, drops to ring3,
    // and validates the full round trip: user code writes a magic value
    // into its own memory, then channel_close (eax=1) returns control
    // to the kernel continuation which verifies the magic with the
    // SMAP-aware usercopy.
    bool ring3_smoke_test() noexcept;

}  // namespace hype::userland
