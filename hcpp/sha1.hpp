#pragma once

#include "hcpp/types.hpp"

namespace hcpp {

    // SHA-1 + HMAC-SHA-1 + PBKDF2-HMAC-SHA1 — the WPA2-PSK key
    // derivation chain (PMK = PBKDF2(passphrase, ssid, 4096, 32)).
    // Self-written per FIPS 180 / RFC 2898, no external crypto.
    struct Sha1 {
        u32 h[5];
        u64 length;
        u8 block[64];
        size_t block_len;
    };

    void sha1_init(Sha1& ctx) noexcept;
    void sha1_update(Sha1& ctx, const void* data, size_t size) noexcept;
    void sha1_final(Sha1& ctx, u8 out[20]) noexcept;
    void sha1(const void* data, size_t size, u8 out[20]) noexcept;

    void hmac_sha1(const void* key, size_t key_size,
                   const void* data, size_t data_size, u8 out[20]) noexcept;

    // PBKDF2-HMAC-SHA1 single-output derivation (WPA2 uses iterations
    // 4096, output 32 bytes).
    void pbkdf2_hmac_sha1(const void* password, size_t password_size,
                          const void* salt, size_t salt_size,
                          u32 iterations, u8* out, size_t out_size) noexcept;
}
