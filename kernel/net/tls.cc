#include "kernel/net/tls.h"

#include "hcpp/memory.hpp"
#include "hcpp/sha256.hpp"
#include "hcpp/x25519.hpp"
#include "hcpp/rng.hpp"
#include "kernel/net/tcp.h"
#include "kernel/net/dns.h"
#include "kernel/serial.hpp"

namespace hype::net {
    namespace {
        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }
        hcpp::size_t slen(const char* s) noexcept {
            hcpp::size_t n = 0;
            while (s[n] != 0) ++n;
            return n;
        }
    }

    void hkdf_extract_sha256(const hcpp::u8* salt, hcpp::size_t salt_len,
                             const hcpp::u8* ikm, hcpp::size_t ikm_len,
                             hcpp::u8 prk[32]) noexcept {
        hcpp::u8 zero_salt[32] = {};
        if (salt == nullptr || salt_len == 0) {
            salt = zero_salt;
            salt_len = 32;
        }
        hcpp::hmac_sha256(salt, salt_len, ikm, ikm_len, prk);
    }

    bool hkdf_expand_sha256(const hcpp::u8 prk[32],
                            const hcpp::u8* info, hcpp::size_t info_len,
                            hcpp::u8* out, hcpp::size_t out_len) noexcept {
        if (out_len == 0 || out_len > 255u * 32u) return false;
        hcpp::u8 t[32];
        hcpp::size_t t_len = 0;
        hcpp::u8 counter = 1;
        hcpp::size_t done = 0;
        // buffer: T | info | counter — hmac key is prk
        hcpp::u8 buf[32 + 256 + 1];
        if (info_len > 256) return false;
        while (done < out_len) {
            copy(buf, t, t_len);
            copy(buf + t_len, info, info_len);
            buf[t_len + info_len] = static_cast<hcpp::u8>(counter);
            hcpp::hmac_sha256(prk, 32, buf, t_len + info_len + 1, t);
            t_len = 32;
            const hcpp::size_t take = (out_len - done < 32) ? out_len - done : 32;
            copy(out + done, t, take);
            done += take;
            ++counter;
        }
        return true;
    }

    bool hkdf_expand_label(const hcpp::u8 secret[32], const char* label,
                           const hcpp::u8* context, hcpp::size_t context_len,
                           hcpp::u8* out, hcpp::u16 out_len) noexcept {
        // hkdf_label: len(2) | 6+"tls13 "+label len byte | "tls13 "+label |
        //             context len byte | context
        static const char prefix[] = "tls13 ";
        hcpp::u8 info[2 + 1 + 6 + 64 + 1 + 256];
        const hcpp::size_t lbl = slen(label);
        if (lbl > 64 || context_len > 255) return false;
        info[0] = static_cast<hcpp::u8>(out_len >> 8);
        info[1] = static_cast<hcpp::u8>(out_len & 0xFF);
        info[2] = static_cast<hcpp::u8>(6 + lbl);
        copy(info + 3, prefix, 6);
        copy(info + 9, label, lbl);
        hcpp::size_t pos = 9 + lbl;
        info[pos++] = static_cast<hcpp::u8>(context_len);
        if (context != nullptr && context_len != 0)
            copy(info + pos, context, context_len);
        pos += context_len;
        return hkdf_expand_sha256(secret, info, pos, out, out_len);
    }

    void tls13_derive_secret(const hcpp::u8 secret[32], const char* label,
                             const hcpp::u8 transcript_hash[32],
                             hcpp::u8 out[32]) noexcept {
        hkdf_expand_label(secret, label, transcript_hash, 32, out, 32);
    }

    hcpp::size_t tls13_build_client_hello(const char* server_name,
                                          const hcpp::u8 ephemeral_pub[32],
                                          const hcpp::u8 random[32],
                                          hcpp::u8* out,
                                          hcpp::size_t cap) noexcept {
        // Layout: record hdr(5) | handshake hdr(4) | body
        // body: legacy_version(2) random(32) session_id_len(1)=0
        //       cipher_suites_len(2)=2 suite(2)=0x1303
        //       compression_len(1)=1 null(1) extensions_len(2) exts...
        const hcpp::size_t sni_len = slen(server_name);
        if (sni_len == 0 || sni_len > 253) return 0;
        // extensions: server_name(0), supported_versions(43), key_share(51)
        // server_name ext data: list_len(2) type(1)=0 name_len(2) name
        const hcpp::size_t sni_data = 2 + 1 + 2 + sni_len;
        const hcpp::size_t sni_ext = 4 + sni_data;
        // supported_versions data: len(1)=2 version(2)=0x0304
        const hcpp::size_t ver_ext = 4 + 1 + 2;
        // key_share data: list_len(2) group(2)=0x001d len(2)=32 key(32)
        const hcpp::size_t ks_ext = 4 + 2 + 2 + 2 + 32;
        // supported_groups data: list_len(2) group(2)=x25519 — 4+2+2
        const hcpp::size_t grp_ext = 4 + 2 + 2;
        // signature_algorithms data: list_len(2) + 4 pairs — 4+2+8
        // (ed25519, ecdsa_secp256r1_sha256, rsa_pss_rsae_sha256, rsa_pkcs1_sha256)
        const hcpp::size_t sig_ext = 4 + 2 + 8;
        // psk_key_exchange_modes data: len(1)=1 psk_dhe_ke(1) — 4+1+1
        const hcpp::size_t psk_ext = 4 + 1 + 1;
        const hcpp::size_t exts = sni_ext + ver_ext + ks_ext + grp_ext +
                                  sig_ext + psk_ext;
        const hcpp::size_t body = 2 + 32 + 1 + 2 + 2 + 1 + 1 + 2 + exts;
        const hcpp::size_t total = 5 + 4 + body;
        if (cap < total) return 0;
        hcpp::u8* p = out;
        // record header: handshake(22), legacy record version 0x0301
        *p++ = 22; *p++ = 3; *p++ = 1;
        *p++ = static_cast<hcpp::u8>((4 + body) >> 8);
        *p++ = static_cast<hcpp::u8>((4 + body) & 0xFF);
        // handshake header: client_hello(1), length(3)
        *p++ = 1;
        *p++ = static_cast<hcpp::u8>((body >> 16) & 0xFF);
        *p++ = static_cast<hcpp::u8>((body >> 8) & 0xFF);
        *p++ = static_cast<hcpp::u8>(body & 0xFF);
        // legacy_version 0x0303
        *p++ = 3; *p++ = 3;
        copy(p, random, 32); p += 32;
        *p++ = 0;  // session id len
        *p++ = 0; *p++ = 2;        // cipher suites len
        *p++ = 0x13; *p++ = 0x03;  // TLS_CHACHA20_POLY1305_SHA256
        *p++ = 1; *p++ = 0;        // one compression: null
        *p++ = static_cast<hcpp::u8>(exts >> 8);
        *p++ = static_cast<hcpp::u8>(exts & 0xFF);
        // server_name
        *p++ = 0; *p++ = 0;
        *p++ = static_cast<hcpp::u8>(sni_data >> 8);
        *p++ = static_cast<hcpp::u8>(sni_data & 0xFF);
        const hcpp::size_t list_len = 1 + 2 + sni_len;
        *p++ = static_cast<hcpp::u8>(list_len >> 8);
        *p++ = static_cast<hcpp::u8>(list_len & 0xFF);
        *p++ = 0;  // host_name
        *p++ = static_cast<hcpp::u8>(sni_len >> 8);
        *p++ = static_cast<hcpp::u8>(sni_len & 0xFF);
        copy(p, server_name, sni_len); p += sni_len;
        // supported_versions
        *p++ = 0; *p++ = 43;
        *p++ = 0; *p++ = 3;
        *p++ = 2; *p++ = 3; *p++ = 4;
        // key_share
        *p++ = 0; *p++ = 51;
        *p++ = 0; *p++ = 38;
        *p++ = 0; *p++ = 36;
        *p++ = 0; *p++ = 0x1d;  // x25519
        *p++ = 0; *p++ = 32;
        copy(p, ephemeral_pub, 32); p += 32;
        // supported_groups: x25519 only
        *p++ = 0; *p++ = 10;
        *p++ = 0; *p++ = 4;
        *p++ = 0; *p++ = 2;
        *p++ = 0; *p++ = 0x1d;
        // signature_algorithms: ed25519(0x0807), ecdsa_p256_sha256(0x0403),
        // rsa_pss_rsae_sha256(0x0804), rsa_pkcs1_sha256(0x0401)
        *p++ = 0; *p++ = 13;
        *p++ = 0; *p++ = 10;
        *p++ = 0; *p++ = 8;
        *p++ = 0x08; *p++ = 0x07;
        *p++ = 0x04; *p++ = 0x03;
        *p++ = 0x08; *p++ = 0x04;
        *p++ = 0x04; *p++ = 0x01;
        // psk_key_exchange_modes: psk_dhe_ke(1)
        *p++ = 0; *p++ = 45;
        *p++ = 0; *p++ = 2;
        *p++ = 1; *p++ = 1;
        return total;
    }

    bool tls_selftest() noexcept {
        // RFC 5869 test case 1 (sha256): ikm 22x0x0b, salt 0x0001..0x0c,
        // info 0xf0..0xf9, L=42 — prk and okm vectors are fixed.
        hcpp::u8 ikm[22];
        for (int i = 0; i < 22; ++i) ikm[i] = 0x0b;
        hcpp::u8 salt[13], info[10];
        for (int i = 0; i < 13; ++i) salt[i] = static_cast<hcpp::u8>(i);
        for (int i = 0; i < 10; ++i) info[i] = static_cast<hcpp::u8>(0xf0 + i);
        hcpp::u8 prk[32];
        hkdf_extract_sha256(salt, 13, ikm, 22, prk);
        // RFC 5869 A.1 PRK (verified against python hashlib reference)
        static const hcpp::u8 want_prk[32] = {
            0x07,0x77,0x09,0x36,0x2c,0x2e,0x32,0xdf,0x0d,0xdc,0x3f,0x0d,
            0xc4,0x7b,0xba,0x63,0x90,0xb6,0xc7,0x3b,0xb5,0x0f,0x9c,0x31,
            0x22,0xec,0x84,0x4a,0xd7,0xc2,0xb3,0xe5};
        bool prk_ok = true;
        for (int i = 0; i < 32; ++i)
            if (prk[i] != want_prk[i]) prk_ok = false;
        if (!prk_ok) {
            serial::write("tls hkdf=fail\r\n");
            return false;
        }
        hcpp::u8 okm[42];
        if (!hkdf_expand_sha256(prk, info, 10, okm, 42)) return false;
        static const hcpp::u8 want_okm[42] = {
            0x3c,0xb2,0x5f,0x25,0xfa,0xac,0xd5,0x7a,0x90,0x43,0x4f,0x64,
            0xd0,0x36,0x2f,0x2a,0x2d,0x2d,0x0a,0x90,0xcf,0x1a,0x5a,0x4c,
            0x5d,0xb0,0x2d,0x56,0xec,0xc4,0xc5,0xbf,0x34,0x00,0x72,0x08,
            0xd5,0xb8,0x87,0x18,0x58,0x65};
        for (int i = 0; i < 42; ++i)
            if (okm[i] != want_okm[i]) {
                serial::write("tls expand=fail\r\n");
                return false;
            }
        // ClientHello structure: sane length, correct type bytes.
        hcpp::u8 rnd[32] = {};
        hcpp::u8 pub[32] = {};
        hcpp::u8 hello[512];
        const hcpp::size_t n = tls13_build_client_hello(
            "example.com", pub, rnd, hello, sizeof(hello));
        if (n == 0 || hello[0] != 22 || hello[5] != 1) {
            serial::write("tls hello=fail\r\n");
            return false;
        }
        serial::write("tls selftest=ok\r\n");
        return true;
    }
    hcpp::size_t tls13_parse_server_hello(const hcpp::u8* msg, hcpp::size_t len,
                                          hcpp::u8 peer_pub[32]) noexcept {
        // record(5) | handshake(4) | body: version(2) random(32)
        // session_id_len(1) session_id(..) cipher(2) compression(1)
        // extensions_len(2) extensions...
        if (len < 5 + 4 + 2 + 32 + 1 + 2 + 1 + 2) return 0;
        if (msg[0] != 22) return 0;
        const hcpp::size_t rec_len = (static_cast<hcpp::size_t>(msg[3]) << 8) | msg[4];
        if (rec_len + 5 > len) return 0;
        if (msg[5] != 2) return 0;  // server_hello
        const hcpp::u8* p = msg + 9;
        if (p[0] != 3 || p[1] != 3) return 0;  // legacy version
        p += 2 + 32;
        const hcpp::size_t sid_len = p[0];
        p += 1 + sid_len;
        if (p + 2 + 1 + 2 > msg + len) return 0;
        if (p[0] != 0x13 || p[1] != 0x03) return 0;  // cipher mismatch
        p += 2;
        p += 1;  // compression null
        const hcpp::size_t exts_len = (static_cast<hcpp::size_t>(p[0]) << 8) | p[1];
        p += 2;
        const hcpp::u8* end = p + exts_len;
        bool have_share = false;
        while (p + 4 <= end && p + 4 <= msg + len) {
            const hcpp::u16 etype = static_cast<hcpp::u16>((p[0] << 8) | p[1]);
            const hcpp::size_t elen = (static_cast<hcpp::size_t>(p[2]) << 8) | p[3];
            p += 4;
            if (p + elen > msg + len) return 0;
            if (etype == 51 && elen == 2 + 2 + 32) {  // key_share
                // group(2) len(2) key(32); accept only x25519
                if (p[0] == 0 && p[1] == 0x1d && p[2] == 0 && p[3] == 32) {
                    copy(peer_pub, p + 4, 32);
                    have_share = true;
                }
            }
            p += elen;
        }
        if (!have_share) return 0;
        return 5 + rec_len;
    }

    void tls13_derive_handshake_keys(const hcpp::u8 shared_secret[32],
                                     const hcpp::u8 transcript_hash[32],
                                     TlsKeys& out) noexcept {
        // RFC 8446 7.1 key schedule, abbreviated to the handshake branch:
        //   early = extract(salt=0, ikm=0)
        //   derived = derive-secret(early, "derived", hash(""))
        //   handshake = extract(salt=derived, ikm=shared_secret)
        //   c/s hs traffic = derive-secret(handshake, "c/s hs traffic", th)
        //   key/iv via hkdf-expand-label "key"/"iv"
        hcpp::u8 zeros[32] = {};
        hcpp::u8 early[32];
        hkdf_extract_sha256(nullptr, 0, zeros, 32, early);
        // hash of empty string is the sha256 of nothing — constant
        static const hcpp::u8 empty_hash[32] = {
            0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,
            0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,
            0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};
        hcpp::u8 derived[32];
        tls13_derive_secret(early, "derived", empty_hash, derived);
        hcpp::u8 handshake[32];
        hkdf_extract_sha256(derived, 32, shared_secret, 32, handshake);
        tls13_derive_secret(handshake, "c hs traffic", transcript_hash,
                            out.client_hs_traffic);
        tls13_derive_secret(handshake, "s hs traffic", transcript_hash,
                            out.server_hs_traffic);
        hkdf_expand_label(out.client_hs_traffic, "key", nullptr, 0,
                          out.client_key, 32);
        hkdf_expand_label(out.server_hs_traffic, "key", nullptr, 0,
                          out.server_key, 32);
        hkdf_expand_label(out.client_hs_traffic, "iv", nullptr, 0,
                          out.client_iv, 12);
        hkdf_expand_label(out.server_hs_traffic, "iv", nullptr, 0,
                          out.server_iv, 12);
        out.valid = true;
    }
    namespace {
        void memzero(void* d, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = 0;
        }
    }

    TlsConn* tls_connect(hcpp::u32 ip, const char* server_name) noexcept {
        static TlsConn slots[2];
        static bool used[2] = {};
        TlsConn* c = nullptr;
        for (int i = 0; i < 2; ++i) {
            if (!used[i]) { used[i] = true; c = &slots[i]; break; }
        }
        if (c == nullptr) return nullptr;
        memzero(c, sizeof(*c));
        c->state = TlsState::Idle;
        hcpp::rng_fill(c->eph_priv, 32);
        hcpp::rng_fill(c->random, 32);
        // clamp per RFC 7748 — x25519() clamps internally, but the
        // base-point multiply consumes the raw scalar here too.
        hcpp::u8 pub[32];
        hcpp::x25519_base(pub, c->eph_priv);
        hcpp::u8 hello[512];
        const hcpp::size_t n = tls13_build_client_hello(
            server_name, pub, c->random, hello, sizeof(hello));
        if (n == 0) { c->state = TlsState::Failed; return nullptr; }
        c->tcp = tcp_connect(ip, 443, 4000);
        if (c->tcp == nullptr) { c->state = TlsState::Failed; return nullptr; }
        if (tcp_send(c->tcp, hello, n) != n) {
            c->state = TlsState::Failed;
            return nullptr;
        }
        // transcript hashes handshake messages without the 5-byte record
        hcpp::sha256_init(c->transcript);
        hcpp::sha256_update(c->transcript, hello + 5, n - 5);
        c->state = TlsState::HelloSent;
        return c;
    }

    bool tls_pump(TlsConn& c) noexcept {
        if (c.state != TlsState::HelloSent || c.tcp == nullptr) return false;
        hcpp::u8 buf[2048];
        // tcp is a byte stream — accumulate until the first record is
        // complete in the buffer (bounded by the buffer itself)
        hcpp::size_t n = 0;
        for (int attempt = 0; attempt < 8; ++attempt) {
            n += tcp_recv(c.tcp, buf + n, sizeof(buf) - n, 3000);
            if (n >= 5) {
                const hcpp::size_t rl = (static_cast<hcpp::size_t>(buf[3]) << 8) | buf[4];
                if (n >= 5 + rl) break;
            }
        }
        if (n < 5) return false;
        if (buf[0] != 22) return false;  // expect handshake record first
        hcpp::u8 peer_pub[32];
        const hcpp::size_t consumed = tls13_parse_server_hello(buf, n, peer_pub);
        if (consumed == 0) {
            c.state = TlsState::Failed;
            return false;
        }
        // extend transcript with the server hello handshake message
        const hcpp::size_t rec_len = (static_cast<hcpp::size_t>(buf[3]) << 8) | buf[4];
        hcpp::sha256_update(c.transcript, buf + 5, rec_len);
        hcpp::u8 shared[32];
        hcpp::x25519(shared, c.eph_priv, peer_pub);
        hcpp::u8 th[32];
        // copy the streaming ctx before final — transcript continues
        hcpp::Sha256 snapshot = c.transcript;
        hcpp::sha256_final(snapshot, th);
        tls13_derive_handshake_keys(shared, th, c.keys);
        c.state = TlsState::HandshakeKeys;
        return true;
    }

    void tls_close(TlsConn& c) noexcept {
        if (c.tcp != nullptr) tcp_close(c.tcp);
        c.tcp = nullptr;
        c.state = TlsState::Idle;
    }

    bool tls_live_selftest() noexcept {
        hcpp::u32 ip = 0;
        if (!dns_resolve("example.com", &ip, 3000)) {
            serial::write("tls live=skip\r\n");
            return false;
        }
        TlsConn* c = tls_connect(ip, "example.com");
        if (c == nullptr) {
            serial::write("tls live=connfail\r\n");
            return false;
        }
        if (tls_pump(*c) && c->keys.valid) {
            serial::write("tls hs=keys\r\n");
            tls_close(*c);
            return true;
        }
        serial::write("tls live=hsfail\r\n");
        tls_close(*c);
        return false;
    }
}

