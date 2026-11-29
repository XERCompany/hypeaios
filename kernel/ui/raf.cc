#include "kernel/ui/raf.h"
#include "kernel/serial.hpp"

namespace hype::ui {
    namespace {
        struct RafEntry {
            RafCallback cb = nullptr;
            void* user = nullptr;
            hcpp::u32 id = 0;
            // generation guard: entries registered mid-dispatch wait
            // one extra pump — the Chromium next-frame rule
            hcpp::u64 registered_at = 0;
            bool live = false;
        };

        constexpr hcpp::u32 raf_max = 32;
        RafEntry entries[raf_max];
        hcpp::u32 next_id = 1;
        hcpp::u64 current_frame = 0;
        bool dispatching = false;
    }

    hcpp::u32 raf_request(RafCallback cb, void* user) noexcept {
        if (cb == nullptr) return 0;
        for (hcpp::u32 i = 0; i < raf_max; ++i) {
            if (!entries[i].live) {
                entries[i].live = true;
                entries[i].cb = cb;
                entries[i].user = user;
                entries[i].id = next_id++;
                entries[i].registered_at = current_frame;
                return entries[i].id;
            }
        }
        return 0;
    }

    bool raf_cancel(hcpp::u32 id) noexcept {
        for (hcpp::u32 i = 0; i < raf_max; ++i) {
            if (entries[i].live && entries[i].id == id) {
                entries[i].live = false;
                return true;
            }
        }
        return false;
    }

    void raf_pump(hcpp::u64 timestamp) noexcept {
        current_frame = timestamp;
        dispatching = true;
        for (hcpp::u32 i = 0; i < raf_max; ++i) {
            if (!entries[i].live) continue;
            // next-frame rule: skip entries born during this very pump
            if (entries[i].registered_at == timestamp &&
                timestamp != 0) {
                // first registration is exempt — frame 0 semantics:
                // an entry registered before any pump runs at pump 1
                continue;
            }
            RafCallback cb = entries[i].cb;
            void* user = entries[i].user;
            entries[i].live = false;  // one-shot: re-register to repeat
            cb(timestamp, user);
        }
        dispatching = false;
        (void)dispatching;
    }

    hcpp::u32 raf_pending_count() noexcept {
        hcpp::u32 n = 0;
        for (hcpp::u32 i = 0; i < raf_max; ++i)
            if (entries[i].live) ++n;
        return n;
    }

    namespace {
        hcpp::u32 selftest_hits = 0;
        void selftest_cb(hcpp::u64, void*) noexcept { ++selftest_hits; }
    }

    bool raf_selftest() noexcept {
        selftest_hits = 0;
        const hcpp::u32 id = raf_request(selftest_cb, nullptr);
        raf_pump(1);
        const bool once = selftest_hits == 1 && raf_pending_count() == 0;
        // re-registration loop: two consecutive pumps -> two hits
        raf_request(selftest_cb, nullptr);
        raf_pump(2);
        raf_pump(3);
        const bool cancel = raf_cancel(raf_request(selftest_cb, nullptr));
        raf_pump(4);
        const bool ok = once && cancel && selftest_hits == 2 && id != 0;
        serial::write(ok ? "raf selftest=ok\r\n" : "raf selftest=fail\r\n");
        return ok;
    }
}
