#pragma once

#include "hcpp/types.hpp"

namespace hcpp {

    // ChaCha20 stream cipher + ChaCha20-Poly1305 AEAD (RFC 8439) —
    // WireGuard's data-path encryption.
    void chacha20_block(const u8 key[32], const u8 nonce[12], u32 counter,
                        u8 out[64]) noexcept;
    void chacha20_xor(const u8 key[32], const u8 nonce[12], u32 counter,
                      const u8* in, u8* out, size_t size) noexcept;

    // AEAD encrypt: ciphertext = plaintext xor stream, tag over
    // aad || pad || ct || pad || lens.
    void chacha20poly1305_encrypt(const u8 key[32], const u8 nonce[12],
                                  const u8* aad, size_t aad_len,
                                  const u8* plain, size_t len,
                                  u8* cipher, u8 tag[16]) noexcept;

    // AEAD decrypt with constant-time-ish tag comparison.
    bool chacha20poly1305_decrypt(const u8 key[32], const u8 nonce[12],
                                  const u8* aad, size_t aad_len,
                                  const u8* cipher, size_t len,
                                  const u8 tag[16], u8* plain) noexcept;
}
