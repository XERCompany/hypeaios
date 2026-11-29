#pragma once

// TLS 1.3 client foundation (RFC 8446): HKDF key schedule, record
// layer, ClientHello construction. Self-contained on hcpp crypto
// (sha256/hmac, chacha20-poly1305, x25519) — no third-party TLS.

#include "hcpp/types.hpp"
#include "hcpp/sha256.hpp"

namespace hype::net { struct TcpConn; }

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

namespace hype::net {

    // ---- handshake state (TLS 1.3, chacha20poly1305/x25519 only) ------

    struct TlsKeys {
        hcpp::u8 client_hs_traffic[32];   // client_handshake_traffic_secret
        hcpp::u8 server_hs_traffic[32];   // server_handshake_traffic_secret
        hcpp::u8 client_hs_key[16];       // chacha20 keys are 32 bytes —
        hcpp::u8 server_hs_key[16];       // these are unused slots, keys
        hcpp::u8 client_key[32];          // live here with 12-byte ivs
        hcpp::u8 server_key[32];
        hcpp::u8 client_iv[12];
        hcpp::u8 server_iv[12];
        bool valid;
    };

    // Parse a ServerHello record (exactly one record, no coalescing).
    // Validates: type 2, cipher suite 0x1303, and extracts the x25519
    // key share into peer_pub. Returns bytes consumed or 0.
    hcpp::size_t tls13_parse_server_hello(const hcpp::u8* msg, hcpp::size_t len,
                                          hcpp::u8 peer_pub[32]) noexcept;

    // Full handshake key derivation once both key shares exist:
    //   early secret -> handshake secret -> traffic secrets -> keys/ivs.
    // transcript_hash covers ClientHello..ServerHello.
    void tls13_derive_handshake_keys(const hcpp::u8 shared_secret[32],
                                     const hcpp::u8 transcript_hash[32],
                                     TlsKeys& out) noexcept;
}

namespace hype::net {

    // TLS 1.3 client driver state. Honest scope: encryption is real
    // (x25519 + chacha20-poly1305 + RFC 8446 key schedule), certificate
    // chain verification is NOT implemented yet — connections are
    // confidential but unauthenticated until the X.509 layer lands.
    enum class TlsState : hcpp::u8 {
        Idle,
        HelloSent,
        HandshakeKeys,
        Failed,
    };

    struct TlsConn {
        TlsState state;
        TcpConn* tcp;
        hcpp::u8 eph_priv[32];
        hcpp::u8 random[32];
        hcpp::Sha256 transcript;         // running handshake hash
        TlsKeys keys;
        hcpp::u8 server_seq;
        hcpp::u8 client_seq;
    };

    // Start: connect tcp to ip:443, send ClientHello for server_name.
    TlsConn* tls_connect(hcpp::u32 ip, const char* server_name) noexcept;

    // Pump incoming bytes; advances handshake. Returns false on failure.
    bool tls_pump(TlsConn& c) noexcept;

    void tls_close(TlsConn& c) noexcept;

    // Integration selftest: HTTPS handshake against example.com through
    // slirp outbound. Prints honest state ("tls hs=keys" when the
    // handshake key derivation succeeds against a live server).
    bool tls_live_selftest() noexcept;
}
