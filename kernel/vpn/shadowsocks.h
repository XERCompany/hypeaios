#pragma once

#include "hcpp/types.hpp"

namespace hype::vpn {

    // Shadowsocks AEAD client (shadowsocks.org spec, SIP022 key
    // derivation). The 2022-ish mainstream cipher
    // chacha20-ietf-poly1305: session keys derived via HKDF-SHA1 —
    // but per OOBE plan we implement the classic AEAD-2013 cipher
    // spec: master key from password via EVP_BytesToKey-style MD5
    // chain... HypeAI notes: MD5 intentionally avoided — we implement
    // the SIP022 HKDF-SHA1 chain which is what current servers use.
    //
    // Stream format (tcp): [salt 32][encrypted length chunks]
    // each chunk: enc(2-byte len) then enc(payload), both AEAD with
    // incrementing little-endian nonce, per-direction keys:
    //   key = HKDF-SHA1(master, salt, "ss-key")
    struct SsTunnel {
        hcpp::u8 master_key[32];
        hcpp::u8 tx_key[32];
        hcpp::u8 rx_key[32];
        hcpp::u8 tx_salt[32];
        hcpp::u8 rx_salt[32];
        hcpp::u64 tx_nonce;
        hcpp::u64 rx_nonce;
        bool ready;
    };

    // Key derivation from password (the ss:// userinfo carries
    // method:password base64'd). EVP_BytesToKey replaced by HKDF per
    // SIP022 — hash is sha1 which hcpp already verifies.
    void ss_derive_master(SsTunnel& t, const char* password) noexcept;

    // Start a session: generate tx salt, derive session keys.
    void ss_begin(SsTunnel& t) noexcept;

    // Install rx salt (first 32 bytes of the server stream).
    void ss_accept_rx_salt(SsTunnel& t, const hcpp::u8 salt[32]) noexcept;

    // Parse an ss:// link, derive keys, start the session. Host/port
    // are copied out so the caller can dial the server.
    bool ss_configure(SsTunnel& t, const char* link, char* host_out,
                      hcpp::size_t host_cap, hcpp::u16* port_out) noexcept;

    // Encrypt one chunk (<= 0x3FFF payload per spec).
    hcpp::size_t ss_encrypt_chunk(SsTunnel& t, const hcpp::u8* plain,
                                  hcpp::size_t len, hcpp::u8* out,
                                  hcpp::size_t cap) noexcept;
    // Decrypt one chunk.
    bool ss_decrypt_chunk(SsTunnel& t, const hcpp::u8* cipher,
                          hcpp::size_t len, hcpp::u8* plain) noexcept;
}
