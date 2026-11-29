#pragma once

// TLS 1.3 client foundation (RFC 8446): HKDF key schedule, record
// layer, ClientHello construction. Self-contained on hcpp crypto
// (sha256/hmac, chacha20-poly1305, x25519) — no third-party TLS.

#include "hcpp/types.hpp"

namespace hype::net {

    // ---- HKDF (RFC 5869) over hmac-sha256 ------------------------------

    void hkdf_extract_sha256(const hcpp::u8* salt, hcpp::size_t salt_len,
                             const hcpp::u8* ikm, hcpp::size_t ikm_len,
                             hcpp::u8 prk[32]) noexcept;

    // expand into out_len <= 255*32 bytes
    bool hkdf_expand_sha256(const hcpp::u8 prk[32],
                            const hcpp::u8* info, hcpp::size_t info_len,
                            hcpp::u8* out, hcpp::size_t out_len) noexcept;

    // TLS 1.3 HKDF-Expand-Label (RFC 8446 7.1):
    //   struct { u16 length; opaque label<7..255>; opaque context<0..255> }
    // label is prefixed with "tls13 " per spec.
    bool hkdf_expand_label(const hcpp::u8 secret[32],
                           const char* label,
                           const hcpp::u8* context, hcpp::size_t context_len,
                           hcpp::u8* out, hcpp::u16 out_len) noexcept;

    // Derive-Secret(secret, label, messages-as-transcript-hash)
    void tls13_derive_secret(const hcpp::u8 secret[32], const char* label,
                             const hcpp::u8 transcript_hash[32],
                             hcpp::u8 out[32]) noexcept;

    // ---- record layer + ClientHello -----------------------------------

    // Builds a TLS 1.3 ClientHello offering exactly one cipher suite
    // (TLS_CHACHA20_POLY1305_SHA256, 0x1303), x25519 key share and SNI.
    // ephemeral_pub is the 32-byte x25519 public key. Returns length.
    hcpp::size_t tls13_build_client_hello(const char* server_name,
                                          const hcpp::u8 ephemeral_pub[32],
                                          const hcpp::u8 random[32],
                                          hcpp::u8* out,
                                          hcpp::size_t cap) noexcept;

    bool tls_selftest() noexcept;
}
