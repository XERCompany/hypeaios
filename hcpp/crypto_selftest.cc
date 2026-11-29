// Boot-time verification of the crypto primitives everything else
// depends on: sha1/pbkdf2 (wpa2), blake2s/chacha20/x25519 (wireguard).
// Known-answer tests straight from the RFCs — a single mismatch means
// memory corruption or a CPU erratum and the marker says which one.

#include "hcpp/blake2s.hpp"
#include "hcpp/chacha20.hpp"
#include "hcpp/sha1.hpp"
#include "hcpp/x25519.hpp"
#include "kernel/serial.hpp"

namespace hcpp {
    namespace {
        bool eq(const u8* a, const u8* b, size_t n) noexcept {
            for (size_t i = 0; i < n; ++i)
                if (a[i] != b[i]) return false;
            return true;
        }
        bool hexval(char c, u8& v) noexcept {
            if (c >= '0' && c <= '9') { v = static_cast<u8>(c - '0'); return true; }
            if (c >= 'a' && c <= 'f') { v = static_cast<u8>(c - 'a' + 10); return true; }
            return false;
        }
        size_t unhex(const char* hexs, u8* out, size_t cap) noexcept {
            size_t n = 0;
            while (hexs[0] != '\0' && hexs[1] != '\0' && n < cap) {
                u8 hi, lo;
                if (!hexval(hexs[0], hi) || !hexval(hexs[1], lo)) break;
                out[n++] = static_cast<u8>((hi << 4) | lo);
                hexs += 2;
            }
            return n;
        }
    }

    bool crypto_selftest() noexcept {
        bool ok = true;
        // sha1("abc")
        {
            u8 out[20], want[20];
            sha1("abc", 3, out);
            unhex("a9993e364706816aba3e25717850c26c9cd0d89d", want, 20);
            if (!eq(out, want, 20)) {
                serial::write("crypto sha1=fail\r\n");
                ok = false;
            }
        }
        // pbkdf2 rfc6070 c=2
        {
            u8 out[20], want[20];
            pbkdf2_hmac_sha1("password", 8, "salt", 4, 2, out, 20);
            unhex("ea6c014dc72d6f8ccd1ed92ace1d41f0d8de8957", want, 20);
            if (!eq(out, want, 20)) {
                serial::write("crypto pbkdf2=fail\r\n");
                ok = false;
            }
        }
        // blake2s("abc")
        {
            u8 out[32], want[32];
            blake2s("abc", 3, out, 32);
            unhex("508c5e8c327c14e2e1a72ba34eeb452f37458b209ed63a294d999b4c86675982", want, 32);
            if (!eq(out, want, 32)) {
                serial::write("crypto blake2s=fail\r\n");
                ok = false;
            }
        }
        // x25519 rfc7748
        {
            u8 scalar[32], point[32], out[32], want[32];
            unhex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4", scalar, 32);
            unhex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c", point, 32);
            unhex("c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552", want, 32);
            x25519(out, scalar, point);
            if (!eq(out, want, 32)) {
                serial::write("crypto x25519=fail\r\n");
                ok = false;
            }
        }
        // chacha20-poly1305 rfc8439 roundtrip + tag
        {
            u8 key[32], nonce[12];
            for (int i = 0; i < 32; ++i) key[i] = static_cast<u8>(0x80 + i);
            u8 nv[12] = {0x07,0,0,0,0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47};
            for (int i = 0; i < 12; ++i) nonce[i] = nv[i];
            u8 aad[12] = {0x50,0x51,0x52,0x53,0xc0,0xc1,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7};
            const char* msg = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
            size_t len = 0;
            while (msg[len] != '\0') ++len;
            u8 cipher[200], tag[16], want[16], back[200];
            chacha20poly1305_encrypt(key, nonce, aad, 12,
                                     reinterpret_cast<const u8*>(msg), len,
                                     cipher, tag);
            unhex("1ae10b594f09e26a7e902ecbd0600691", want, 16);
            if (!eq(tag, want, 16)) {
                serial::write("crypto chacha20=fail\r\n");
                ok = false;
            } else if (!chacha20poly1305_decrypt(key, nonce, aad, 12,
                                                 cipher, len, tag, back)) {
                serial::write("crypto chacha20rt=fail\r\n");
                ok = false;
            }
        }
        if (ok) serial::write("crypto selftest=ok\r\n");
        return ok;
    }
}
