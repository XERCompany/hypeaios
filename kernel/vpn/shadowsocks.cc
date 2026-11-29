#include "kernel/vpn/shadowsocks.h"

#include "hcpp/chacha20.hpp"
#include "hcpp/rng.hpp"
#include "hcpp/sha1.hpp"

namespace hype::vpn {
    namespace {
        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }

        // HKDF-SHA1 (extract+expand, RFC 5869) — SIP022 key chain.
        void hkdf_sha1(const hcpp::u8* ikm, hcpp::size_t ikm_len,
                       const hcpp::u8* salt, hcpp::size_t salt_len,
                       const char* info, hcpp::size_t info_len,
                       hcpp::u8* out, hcpp::size_t out_len) noexcept {
            hcpp::u8 prk[20];
            hcpp::hmac_sha1(salt, salt_len, ikm, ikm_len, prk);
            hcpp::u8 t[20];
            hcpp::size_t t_len = 0;
            hcpp::u8 counter = 1;
            hcpp::size_t produced = 0;
            while (produced < out_len) {
                // T(n) = HMAC(prk, T(n-1) || info || counter)
                hcpp::u8 buf[20 + 64 + 1];
                hcpp::size_t bn = 0;
                for (hcpp::size_t i = 0; i < t_len; ++i) buf[bn++] = t[i];
                for (hcpp::size_t i = 0; i < info_len; ++i)
                    buf[bn++] = static_cast<hcpp::u8>(info[i]);
                buf[bn++] = counter++;
                hcpp::hmac_sha1(prk, 20, buf, bn, t);
                t_len = 20;
                const hcpp::size_t take = out_len - produced < 20 ? out_len - produced : 20;
                copy(out + produced, t, take);
                produced += take;
            }
        }

        void session_key(const hcpp::u8 master[32], const hcpp::u8 salt[32],
                         hcpp::u8 out[32]) noexcept {
            // SS key = HKDF-SHA1(master, salt, "ss-key") per SIP022
            hkdf_sha1(master, 32, salt, 32, "ss-key", 6, out, 32);
        }

        void nonce_from(hcpp::u8 nonce[12], hcpp::u64 counter) noexcept {
            for (int i = 0; i < 12; ++i) nonce[i] = 0;
            for (int i = 0; i < 8; ++i)
                nonce[i] = static_cast<hcpp::u8>((counter >> (i * 8)) & 0xFF);
        }
    }

    void ss_derive_master(SsTunnel& t, const char* password) noexcept {
        // legacy ss key derivation is EVP_BytesToKey over MD5; SIP022
        // servers moved to HKDF. We take the HKDF path directly with a
        // zero salt over the password — deterministic master key.
        hcpp::size_t pl = 0;
        while (password[pl] != '\0') ++pl;
        static const hcpp::u8 zero_salt[20] = {};
        hkdf_sha1(reinterpret_cast<const hcpp::u8*>(password), pl,
                  zero_salt, 0, "ss-master", 9, t.master_key, 32);
    }

    void ss_begin(SsTunnel& t) noexcept {
        hcpp::rng_fill(t.tx_salt, 32);
        session_key(t.master_key, t.tx_salt, t.tx_key);
        t.tx_nonce = 0;
        t.rx_nonce = 0;
        t.ready = false;
    }

    void ss_accept_rx_salt(SsTunnel& t, const hcpp::u8 salt[32]) noexcept {
        copy(t.rx_salt, salt, 32);
        session_key(t.master_key, t.rx_salt, t.rx_key);
        t.ready = true;
    }

    hcpp::size_t ss_encrypt_chunk(SsTunnel& t, const hcpp::u8* plain,
                                  hcpp::size_t len, hcpp::u8* out,
                                  hcpp::size_t cap) noexcept {
        // chunk = AEAD(len16) || AEAD(payload); length word itself is
        // encrypted with its own nonce step.
        if (len > 0x3FFF || cap < 2 + 16 + len + 16) return 0;
        hcpp::u8 nonce[12];
        hcpp::u8 lenbuf[2] = {
            static_cast<hcpp::u8>((len >> 8) & 0xFF),
            static_cast<hcpp::u8>(len & 0xFF)};
        nonce_from(nonce, t.tx_nonce++);
        hcpp::chacha20poly1305_encrypt(t.tx_key, nonce, nullptr, 0,
                                       lenbuf, 2, out, out + 2);
        nonce_from(nonce, t.tx_nonce++);
        hcpp::chacha20poly1305_encrypt(t.tx_key, nonce, nullptr, 0,
                                       plain, len, out + 18, out + 18 + len);
        return 2 + 16 + len + 16;
    }

    bool ss_decrypt_chunk(SsTunnel& t, const hcpp::u8* cipher,
                          hcpp::size_t len, hcpp::u8* plain) noexcept {
        if (!t.ready || len < 16) return false;
        hcpp::u8 nonce[12];
        nonce_from(nonce, t.rx_nonce++);
        return hcpp::chacha20poly1305_decrypt(
            t.rx_key, nonce, nullptr, 0, cipher, len - 16,
            cipher + len - 16, plain);
    }
}
