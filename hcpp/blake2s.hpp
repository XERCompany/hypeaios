#pragma once

#include "hcpp/types.hpp"

namespace hcpp {

    // BLAKE2s (RFC 7693) — WireGuard's hashing/MAC/KDF primitive.
    struct Blake2s {
        u32 h[8];
        u64 count;
        u8 buf[64];
        size_t buf_len;
    };

    void blake2s_init(Blake2s& ctx, const void* key, size_t key_size,
                      size_t out_size) noexcept;
    void blake2s_update(Blake2s& ctx, const void* data, size_t size) noexcept;
    void blake2s_final(Blake2s& ctx, u8* out, size_t out_size) noexcept;
    void blake2s(const void* data, size_t size, u8* out,
                 size_t out_size) noexcept;
    void blake2s_keyed(const void* key, size_t key_size, const void* data,
                       size_t size, u8* out, size_t out_size) noexcept;
}
