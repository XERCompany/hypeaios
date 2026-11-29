#pragma once

// requestAnimationFrame — the Chromium frame-callback scheduler
// pattern, kernel-side. Semantics follow the web platform exactly
// (HTML spec / Chromium cc::Scheduler behavior):
//
//   - raf_request(cb) registers a one-shot callback to run before
//     the next frame repaint; returns a nonzero integer handle.
//   - callbacks receive a monotonically increasing frame timestamp
//     (in frame ticks) exactly like DOMHighResTimeStamp.
//   - a callback that re-registers itself fires every frame — the
//     canonical animation loop.
//   - callbacks registered DURING a frame dispatch fire in the NEXT
//     frame, never the current one (prevents same-frame recursion).
//   - raf_cancel(handle) removes a pending registration.
//
// The consumer (oobe/desktop/browser shells) calls raf_pump() exactly
// once per frame before painting — the BeginFrame equivalent.

#include "hcpp/types.hpp"

namespace hype::ui {

    typedef void (*RafCallback)(hcpp::u64 timestamp, void* user) noexcept;

    hcpp::u32 raf_request(RafCallback cb, void* user = nullptr) noexcept;
    bool raf_cancel(hcpp::u32 id) noexcept;

    // Dispatches all callbacks registered for this frame in
    // registration order. timestamp is the frame counter of the
    // consumer's frame loop.
    void raf_pump(hcpp::u64 timestamp) noexcept;

    hcpp::u32 raf_pending_count() noexcept;
    bool raf_selftest() noexcept;
}
