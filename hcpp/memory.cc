#include "hcpp/memory.hpp"

namespace hcpp {

    void *copy(void *destination, const void *source, size_t bytes) noexcept {
        auto *dst = static_cast<u8 *>(destination);
        const auto *src = static_cast<const u8 *>(source);
        // Word-wise copy: byte loops over multi-megabyte blits were the
        // hot path of the compositor. 8 bytes per iteration plus head/tail
        // alignment fixups; copy() requires non-overlapping ranges.
        while (bytes != 0 && (reinterpret_cast<uintptr_t>(dst) & 7u) != 0) {
            *dst++ = *src++;
            --bytes;
        }
        auto *wdst = reinterpret_cast<u64 *>(dst);
        const auto *wsrc = reinterpret_cast<const u64 *>(src);
        while (bytes >= 8) {
            *wdst++ = *wsrc++;
            bytes -= 8;
        }
        dst = reinterpret_cast<u8 *>(wdst);
        src = reinterpret_cast<const u8 *>(wsrc);
        while (bytes != 0) {
            *dst++ = *src++;
            --bytes;
        }
        return destination;
    }

    void *move(void *destination, const void *source, size_t bytes) noexcept {
        auto *dst = static_cast<u8 *>(destination);
        const auto *src = static_cast<const u8 *>(source);

        if (dst == src || bytes == 0) {
            return destination;
        }

        if (dst < src) {
            for (size_t i = 0; i < bytes; ++i) {
                dst[i] = src[i];
            }
        } else {
            for (size_t i = bytes; i > 0; --i) {
                dst[i - 1] = src[i - 1];
            }
        }
        return destination;
    }

    void *set(void *destination, u8 value, size_t bytes) noexcept {
        auto *dst = static_cast<u8 *>(destination);
        while (bytes != 0 && (reinterpret_cast<uintptr_t>(dst) & 7u) != 0) {
            *dst++ = value;
            --bytes;
        }
        u64 pattern = value;
        pattern |= pattern << 8;
        pattern |= pattern << 16;
        pattern |= pattern << 32;
        auto *wdst = reinterpret_cast<u64 *>(dst);
        while (bytes >= 8) {
            *wdst++ = pattern;
            bytes -= 8;
        }
        dst = reinterpret_cast<u8 *>(wdst);
        while (bytes != 0) {
            *dst++ = value;
            --bytes;
        }
        return destination;
    }

    int compare(const void *left, const void *right, size_t bytes) noexcept {
        const auto *a = static_cast<const u8 *>(left);
        const auto *b = static_cast<const u8 *>(right);
        for (size_t i = 0; i < bytes; ++i) {
            if (a[i] != b[i]) {
                return static_cast<int>(a[i]) - static_cast<int>(b[i]);
            }
        }
        return 0;
    }

}  // namespace hcpp
