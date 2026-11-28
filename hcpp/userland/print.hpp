#pragma once

// Userland text output over the channel write service.
//
// The write channel accepts at most 240 bytes per invocation; print()
// chunks longer strings automatically. Numbers print in decimal or hex
// without any libc formatting - pure hcpp.

#include "../types.hpp"
#include "channel.hpp"

namespace hcpp::userland {

    inline void print(const char* text) {
        if (text == nullptr) return;
        size_t len = 0;
        while (text[len] != 0) ++len;
        while (len > 0) {
            const size_t chunk = len > 240 ? 240 : len;
            write(text, chunk);
            text += chunk;
            len -= chunk;
        }
    }

    inline void print_char(char c) { putc(c); }

    inline void print_u64(u64 value) {
        char buf[20];
        int pos = 20;
        if (value == 0) {
            putc('0');
            return;
        }
        while (value != 0) {
            buf[--pos] = static_cast<char>('0' + value % 10);
            value /= 10;
        }
        write(buf + pos, static_cast<size_t>(20 - pos));
    }

    inline void print_hex64(u64 value) {
        print("0x");
        for (int shift = 60; shift >= 0; shift -= 4) {
            const u64 digit = (value >> shift) & 0xF;
            putc(static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10));
        }
    }

    inline void println(const char* text) {
        print(text);
        putc('\n');
    }

}  // namespace hcpp::userland
