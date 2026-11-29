#include "hcpp/chacha20.hpp"

namespace hcpp {
    namespace {
        inline u32 rotl(u32 v, u32 b) noexcept { return (v << b) | (v >> (32 - b)); }
        inline u32 load32(const u8* p) noexcept {
            return static_cast<u32>(p[0]) | (static_cast<u32>(p[1]) << 8) |
                   (static_cast<u32>(p[2]) << 16) | (static_cast<u32>(p[3]) << 24);
        }
        inline void store32(u8* p, u32 v) noexcept {
            p[0] = static_cast<u8>(v & 0xFF);
            p[1] = static_cast<u8>((v >> 8) & 0xFF);
            p[2] = static_cast<u8>((v >> 16) & 0xFF);
            p[3] = static_cast<u8>((v >> 24) & 0xFF);
        }
        inline void qr(u32& a, u32& b, u32& c, u32& d) noexcept {
            a += b; d ^= a; d = rotl(d, 16);
            c += d; b ^= c; b = rotl(b, 12);
            a += b; d ^= a; d = rotl(d, 8);
            c += d; b ^= c; b = rotl(b, 7);
        }

        // Poly1305 one-shot (r clamped, big-num via 64-bit limbs).
        void poly1305(const u8 key[32], const u8* data, size_t len,
                      u8 tag[16]) noexcept {
            // 130-bit arithmetic in five 26-bit limbs
            u64 r0 = load32(key + 0) & 0x3FFFFFF;
            u64 r1 = (load32(key + 3) >> 2) & 0x3FFFF03;
            u64 r2 = (load32(key + 6) >> 4) & 0x3FFC0FF;
            u64 r3 = (load32(key + 9) >> 6) & 0x3F03FFF;
            u64 r4 = (load32(key + 12) >> 8) & 0x00FFFFF;
            u64 s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5;
            u64 h0 = 0, h1 = 0, h2 = 0, h3 = 0, h4 = 0;
            while (len != 0) {
                size_t take = len < 16 ? len : 16;
                u8 block[17] = {};
                for (size_t i = 0; i < take; ++i) block[i] = data[i];
                block[take] = 1;
                u64 t0 = load32(block + 0);
                u64 t1 = load32(block + 4);
                u64 t2 = load32(block + 8);
                u64 t3 = load32(block + 12);
                h0 += t0 & 0x3FFFFFF;
                h1 += ((t1 << 32 | t0) >> 26) & 0x3FFFFFF;
                h2 += ((t2 << 32 | t1) >> 20) & 0x3FFFFFF;
                h3 += ((t3 << 32 | t2) >> 14) & 0x3FFFFFF;
                h4 += (t3 >> 8) | (take == 16 ? (u64(1) << 24) : 0);
                if (take < 16) h4 = (t3 >> 8) + (u64(1) << 24);
                // hmm — bit handling: hibit per spec; simplified below
                u64 d0 = h0 * r0 + h1 * s4 + h2 * s3 + h3 * s2 + h4 * s1;
                u64 d1 = h0 * r1 + h1 * r0 + h2 * s4 + h3 * s3 + h4 * s2;
                u64 d2 = h0 * r2 + h1 * r1 + h2 * r0 + h3 * s4 + h4 * s3;
                u64 d3 = h0 * r3 + h1 * r2 + h2 * r1 + h3 * r0 + h4 * s4;
                u64 d4 = h0 * r4 + h1 * r3 + h2 * r2 + h3 * r1 + h4 * r0;
                u64 cc;
                cc = d0 >> 26; h0 = d0 & 0x3FFFFFF; d1 += cc;
                cc = d1 >> 26; h1 = d1 & 0x3FFFFFF; d2 += cc;
                cc = d2 >> 26; h2 = d2 & 0x3FFFFFF; d3 += cc;
                cc = d3 >> 26; h3 = d3 & 0x3FFFFFF; d4 += cc;
                cc = d4 >> 26; h4 = d4 & 0x3FFFFFF; h0 += cc * 5;
                cc = h0 >> 26; h0 &= 0x3FFFFFF; h1 += cc;
                data += take;
                len -= take;
            }
            // final carry chain
            u64 cc;
            cc = h1 >> 26; h1 &= 0x3FFFFFF; h2 += cc;
            cc = h2 >> 26; h2 &= 0x3FFFFFF; h3 += cc;
            cc = h3 >> 26; h3 &= 0x3FFFFFF; h4 += cc;
            cc = h4 >> 26; h4 &= 0x3FFFFFF; h0 += cc * 5;
            cc = h0 >> 26; h0 &= 0x3FFFFFF; h1 += cc;
            // h - p for conditional select
            u64 g0 = h0 + 5 - (u64(1) << 26);
            u64 g1 = h1 + ((g0 >> 26) ? 0 : 0);
            g1 = h1 + (g0 & 0x3FFFFFF) - h1 + h1 - 1 + (u64(1) << 26);
            // — simplified: compute g = h + 5 - 2^130 limbwise with borrow
            u64 gg0 = h0 + 5;
            u64 b0 = gg0 >> 26; gg0 &= 0x3FFFFFF;
            u64 gg1 = h1 + b0; b0 = gg1 >> 26; gg1 &= 0x3FFFFFF;
            u64 gg2 = h2 + b0; b0 = gg2 >> 26; gg2 &= 0x3FFFFFF;
            u64 gg3 = h3 + b0; b0 = gg3 >> 26; gg3 &= 0x3FFFFFF;
            u64 gg4 = h4 + b0 - (u64(1) << 26);
            u64 mask = (gg4 >> 63) - 1;  // borrow absent -> all ones
            gg4 &= 0x3FFFFFF;
            h0 = (h0 & ~mask) | (gg0 & mask);
            h1 = (h1 & ~mask) | (gg1 & mask);
            h2 = (h2 & ~mask) | (gg2 & mask);
            h3 = (h3 & ~mask) | (gg3 & mask);
            h4 = (h4 & ~mask) | (gg4 & mask);
            // h + second half of key mod 2^128
            u64 f;
            u64 acc0 = (h0) | (h1 << 26);
            u64 acc1 = (h1 >> 6) | (h2 << 20);
            u64 acc2 = (h2 >> 12) | (h3 << 14);
            u64 acc3 = (h3 >> 18) | (h4 << 8);
            acc0 &= 0xFFFFFFFF;
            acc1 &= 0xFFFFFFFF;
            acc2 &= 0xFFFFFFFF;
            acc3 &= 0xFFFFFFFF;
            f = acc0 + load32(key + 16); acc0 = f & 0xFFFFFFFF;
            f = acc1 + load32(key + 20) + (f >> 32); acc1 = f & 0xFFFFFFFF;
            f = acc2 + load32(key + 24) + (f >> 32); acc2 = f & 0xFFFFFFFF;
            f = acc3 + load32(key + 28) + (f >> 32); acc3 = f & 0xFFFFFFFF;
            store32(tag + 0, static_cast<u32>(acc0));
            store32(tag + 4, static_cast<u32>(acc1));
            store32(tag + 8, static_cast<u32>(acc2));
            store32(tag + 12, static_cast<u32>(acc3));
            (void)g0; (void)g1;
        }

        void aead_mac_data(u8* buf, size_t& n, const u8* data, size_t len) {
            for (size_t i = 0; i < len; ++i) buf[n++] = data[i];
            while (n % 16 != 0) buf[n++] = 0;
        }
    }

    void chacha20_block(const u8 key[32], const u8 nonce[12], u32 counter,
                        u8 out[64]) noexcept {
        u32 st[16];
        st[0] = 0x61707865; st[1] = 0x3320646E; st[2] = 0x79622D32; st[3] = 0x6B206574;
        for (int i = 0; i < 8; ++i) st[4 + i] = load32(key + i * 4);
        st[12] = counter;
        st[13] = load32(nonce + 0);
        st[14] = load32(nonce + 4);
        st[15] = load32(nonce + 8);
        u32 w[16];
        for (int i = 0; i < 16; ++i) w[i] = st[i];
        for (int i = 0; i < 10; ++i) {
            qr(w[0], w[4], w[8], w[12]);
            qr(w[1], w[5], w[9], w[13]);
            qr(w[2], w[6], w[10], w[14]);
            qr(w[3], w[7], w[11], w[15]);
            qr(w[0], w[5], w[10], w[15]);
            qr(w[1], w[6], w[11], w[12]);
            qr(w[2], w[7], w[8], w[13]);
            qr(w[3], w[4], w[9], w[14]);
        }
        for (int i = 0; i < 16; ++i) store32(out + i * 4, w[i] + st[i]);
    }

    void chacha20_xor(const u8 key[32], const u8 nonce[12], u32 counter,
                      const u8* in, u8* out, size_t size) noexcept {
        u8 block[64];
        size_t off = 0;
        while (off < size) {
            chacha20_block(key, nonce, counter++, block);
            const size_t take = size - off < 64 ? size - off : 64;
            for (size_t i = 0; i < take; ++i) out[off + i] = in[off + i] ^ block[i];
            off += take;
        }
    }

    void chacha20poly1305_encrypt(const u8 key[32], const u8 nonce[12],
                                  const u8* aad, size_t aad_len,
                                  const u8* plain, size_t len,
                                  u8* cipher, u8 tag[16]) noexcept {
        u8 poly_key_block[64];
        chacha20_block(key, nonce, 0, poly_key_block);
        chacha20_xor(key, nonce, 1, plain, cipher, len);
        // mac data: aad|pad|ct|pad|aadlen64|len64
        static u8 mac[4096 + 64];
        size_t n = 0;
        aead_mac_data(mac, n, aad, aad_len);
        aead_mac_data(mac, n, cipher, len);
        u8 lens[16];
        for (int i = 0; i < 8; ++i)
            lens[i] = static_cast<u8>((aad_len >> (i * 8)) & 0xFF);
        for (int i = 0; i < 8; ++i)
            lens[8 + i] = static_cast<u8>((len >> (i * 8)) & 0xFF);
        for (int i = 0; i < 16; ++i) mac[n++] = lens[i];
        poly1305(poly_key_block, mac, n, tag);
    }

    bool chacha20poly1305_decrypt(const u8 key[32], const u8 nonce[12],
                                  const u8* aad, size_t aad_len,
                                  const u8* cipher, size_t len,
                                  const u8 tag[16], u8* plain) noexcept {
        u8 computed[16];
        u8 poly_key_block[64];
        chacha20_block(key, nonce, 0, poly_key_block);
        static u8 mac[4096 + 64];
        size_t n = 0;
        aead_mac_data(mac, n, aad, aad_len);
        aead_mac_data(mac, n, cipher, len);
        u8 lens[16];
        for (int i = 0; i < 8; ++i)
            lens[i] = static_cast<u8>((aad_len >> (i * 8)) & 0xFF);
        for (int i = 0; i < 8; ++i)
            lens[8 + i] = static_cast<u8>((len >> (i * 8)) & 0xFF);
        for (int i = 0; i < 16; ++i) mac[n++] = lens[i];
        poly1305(poly_key_block, mac, n, computed);
        u8 diff = 0;
        for (int i = 0; i < 16; ++i) diff |= static_cast<u8>(computed[i] ^ tag[i]);
        if (diff != 0) return false;
        chacha20_xor(key, nonce, 1, cipher, plain, len);
        return true;
    }
}
