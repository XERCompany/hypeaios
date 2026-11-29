#include "kernel/keystatedead.h"

namespace hype::keystatedead {

    namespace {
        hcpp::u8 g_trail[key_trail_cap]{};
        hcpp::u32 g_pos = 0;
        hcpp::u32 g_count = 0;
    }

    void note_key(hcpp::u8 scancode) noexcept {
        g_trail[g_pos % key_trail_cap] = scancode;
        ++g_pos;
        if (g_count < key_trail_cap) ++g_count;
    }

    hcpp::u32 trail(hcpp::u8* out, hcpp::u32 cap) noexcept {
        const hcpp::u32 n = g_count < cap ? g_count : cap;
        const hcpp::u32 start =
            g_count < key_trail_cap ? 0 : (g_pos % key_trail_cap);
        for (hcpp::u32 i = 0; i < n; ++i) {
            out[i] = g_trail[(start + i) % key_trail_cap];
        }
        return n;
    }

}
