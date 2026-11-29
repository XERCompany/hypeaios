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

namespace {

    int ss_b64val(char c) noexcept {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        if (c == '-' || c == '_') return c == '-' ? 62 : 63;  // url-safe alphabet
        return -1;
    }

    // Returns decoded byte count, 0 on malformed input. '=' padding and
    // url-safe alphabet are both tolerated (ss links are often unpadded).
    hcpp::size_t ss_b64decode(const char* in, hcpp::size_t len,
                              hcpp::u8* out, hcpp::size_t cap) noexcept {
        hcpp::size_t n = 0;
        int acc = 0, bits = 0;
        for (hcpp::size_t i = 0; i < len; ++i) {
            if (in[i] == '=') break;
            const int v = ss_b64val(in[i]);
            if (v < 0) return 0;
            acc = (acc << 6) | v;
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                if (n >= cap) return 0;
                out[n++] = static_cast<hcpp::u8>((acc >> bits) & 0xFF);
            }
        }
        return n;
    }

    // Minimal ss:// link parser (RFC 3986 userinfo form):
    //   ss://base64(method:password@host:port)
    //   ss://base64(method:password)@host:port
    // Both decode to the same fields. Returns false when the link does
    // not parse; chacha20-ietf-poly1305 is the only method we implement.
    bool parse_ss_link(const char* link, char* host, hcpp::size_t host_cap,
                       hcpp::u16* port, char* password,
                       hcpp::size_t pass_cap) {
        if (link == nullptr) return false;
        const char* p = link;
        if (p[0] == 's' && p[1] == 's' && p[2] == ':' && p[3] == '/' && p[4] == '/')
            p += 5;
        else
            return false;
        // find '@' — splits userinfo from host:port; in the fully-encoded
        // form there is no '@' and the host lives inside the blob.
        const char* at = nullptr;
        for (const char* q = p; *q != 0 && *q != '#' && *q != '?'; ++q) {
            if (*q == '@') at = q;
        }
        char userinfo[192] = {};
        const char* hostpart = nullptr;
        if (at != nullptr) {
            // decode base64 userinfo method:password
            hcpp::u8 decoded[128] = {};
            hcpp::size_t dn = ss_b64decode(p, static_cast<hcpp::size_t>(at - p),
                                           decoded, sizeof(decoded));
            if (dn == 0) return false;
            hcpp::size_t i = 0;
            for (; i < dn && i < sizeof(userinfo) - 1; ++i) userinfo[i] = static_cast<char>(decoded[i]);
            userinfo[i] = 0;
            hostpart = at + 1;
        } else {
            // fully-encoded: decode everything up to '#'/'?'
            hcpp::size_t rawlen = 0;
            while (p[rawlen] != 0 && p[rawlen] != '#' && p[rawlen] != '?') ++rawlen;
            hcpp::u8 decoded[192] = {};
            hcpp::size_t dn = ss_b64decode(p, rawlen, decoded, sizeof(decoded));
            if (dn == 0) return false;
            // blob is method:password@host:port
            hcpp::size_t i;
            for (i = 0; i < dn && i < sizeof(userinfo) - 1 && decoded[i] != '@'; ++i)
                userinfo[i] = static_cast<char>(decoded[i]);
            userinfo[i] = 0;
            if (i >= dn || decoded[i] != '@') return false;
            static char hostbuf[128];
            hcpp::size_t hi = 0;
            for (++i; i < dn && hi < sizeof(hostbuf) - 1; ++i)
                hostbuf[hi++] = static_cast<char>(decoded[i]);
            hostbuf[hi] = 0;
            hostpart = hostbuf;
        }
        // userinfo: method ':' password — strip method up to first ':'
        const char* colon = nullptr;
        for (const char* q = userinfo; *q != 0; ++q) {
            if (*q == ':') { colon = q; break; }
        }
        if (colon == nullptr) return false;
        hcpp::size_t pi = 0;
        for (const char* q = colon + 1; *q != 0 && pi < pass_cap - 1; ++q)
            password[pi++] = *q;
        password[pi] = 0;
        // hostpart: host ':' port — scan ':' backwards
        const char* pcolon = nullptr;
        hcpp::size_t hl = 0;
        while (hostpart[hl] != 0) {
            if (hostpart[hl] == ':') pcolon = hostpart + hl;
            ++hl;
        }
        if (pcolon == nullptr) return false;
        hcpp::size_t hi = 0;
        for (const char* q = hostpart; q != pcolon && hi < host_cap - 1; ++q)
            host[hi++] = *q;
        host[hi] = 0;
        hcpp::u32 pv = 0;
        for (const char* q = pcolon + 1; *q >= '0' && *q <= '9'; ++q)
            pv = pv * 10 + static_cast<hcpp::u32>(*q - '0');
        if (pv == 0 || pv > 65535) return false;
        *port = static_cast<hcpp::u16>(pv);
        return true;
    }

}  // namespace

namespace hype::vpn {

    bool ss_configure(SsTunnel& t, const char* link, char* host_out,
                      hcpp::size_t host_cap, hcpp::u16* port_out) noexcept {
        char host[128] = {};
        char password[96] = {};
        hcpp::u16 port = 0;
        if (!parse_ss_link(link, host, sizeof(host), &port, password, sizeof(password)))
            return false;
        ss_derive_master(t, password);
        ss_begin(t);
        if (host_out != nullptr && host_cap != 0) {
            hcpp::size_t i = 0;
            while (host[i] != 0 && i < host_cap - 1) {
                host_out[i] = host[i];
                ++i;
            }
            host_out[i] = 0;
        }
        if (port_out != nullptr) *port_out = port;
        return true;
    }

}  // namespace hype::vpn
