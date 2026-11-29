#include "hcpp/sha1.hpp"

namespace hcpp {
    namespace {
        inline u32 rol(u32 v, u32 bits) noexcept {
            return (v << bits) | (v >> (32 - bits));
        }
        inline u32 load_be32(const u8* p) noexcept {
            return (static_cast<u32>(p[0]) << 24) |
                   (static_cast<u32>(p[1]) << 16) |
                   (static_cast<u32>(p[2]) << 8) | static_cast<u32>(p[3]);
        }
        inline void store_be32(u8* p, u32 v) noexcept {
            p[0] = static_cast<u8>((v >> 24) & 0xFF);
            p[1] = static_cast<u8>((v >> 16) & 0xFF);
            p[2] = static_cast<u8>((v >> 8) & 0xFF);
            p[3] = static_cast<u8>(v & 0xFF);
        }

        void compress(Sha1& ctx, const u8 block[64]) noexcept {
            u32 w[80];
            for (int i = 0; i < 16; ++i) w[i] = load_be32(block + i * 4);
            for (int i = 16; i < 80; ++i)
                w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
            u32 a = ctx.h[0], b = ctx.h[1], c = ctx.h[2], d = ctx.h[3], e = ctx.h[4];
            for (int i = 0; i < 80; ++i) {
                u32 f, k;
                if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999; }
                else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
                else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
                else { f = b ^ c ^ d; k = 0xCA62C1D6; }
                const u32 tmp = rol(a, 5) + f + e + k + w[i];
                e = d; d = c; c = rol(b, 30); b = a; a = tmp;
            }
            ctx.h[0] += a; ctx.h[1] += b; ctx.h[2] += c; ctx.h[3] += d; ctx.h[4] += e;
        }
    }

    void sha1_init(Sha1& ctx) noexcept {
        ctx.h[0] = 0x67452301; ctx.h[1] = 0xEFCDAB89; ctx.h[2] = 0x98BADCFE;
        ctx.h[3] = 0x10325476; ctx.h[4] = 0xC3D2E1F0;
        ctx.length = 0;
        ctx.block_len = 0;
    }

    void sha1_update(Sha1& ctx, const void* data, size_t size) noexcept {
        const u8* p = static_cast<const u8*>(data);
        ctx.length += size;
        while (size != 0) {
            const size_t take = size < 64 - ctx.block_len ? size : 64 - ctx.block_len;
            for (size_t i = 0; i < take; ++i) ctx.block[ctx.block_len + i] = p[i];
            ctx.block_len += take;
            p += take;
            size -= take;
            if (ctx.block_len == 64) {
                compress(ctx, ctx.block);
                ctx.block_len = 0;
            }
        }
    }

    void sha1_final(Sha1& ctx, u8 out[20]) noexcept {
        const u64 bit_len = ctx.length * 8;
        u8 pad = 0x80;
        sha1_update(ctx, &pad, 1);
        pad = 0;
        while (ctx.block_len != 56) sha1_update(ctx, &pad, 1);
        u8 len_bytes[8];
        for (int i = 0; i < 8; ++i)
            len_bytes[i] = static_cast<u8>((bit_len >> (56 - i * 8)) & 0xFF);
        // length append must not count toward the total — patch directly
        for (int i = 0; i < 8; ++i) ctx.block[ctx.block_len + i] = len_bytes[i];
        compress(ctx, ctx.block);
        for (int i = 0; i < 5; ++i) store_be32(out + i * 4, ctx.h[i]);
    }

    void sha1(const void* data, size_t size, u8 out[20]) noexcept {
        Sha1 ctx;
        sha1_init(ctx);
        sha1_update(ctx, data, size);
        sha1_final(ctx, out);
    }

    void hmac_sha1(const void* key, size_t key_size,
                   const void* data, size_t data_size, u8 out[20]) noexcept {
        u8 kblock[64];
        for (int i = 0; i < 64; ++i) kblock[i] = 0;
        if (key_size > 64) {
            u8 kh[20];
            sha1(key, key_size, kh);
            for (int i = 0; i < 20; ++i) kblock[i] = kh[i];
        } else {
            const u8* kb = static_cast<const u8*>(key);
            for (size_t i = 0; i < key_size; ++i) kblock[i] = kb[i];
        }
        u8 ipad[64], opad[64];
        for (int i = 0; i < 64; ++i) {
            ipad[i] = static_cast<u8>(kblock[i] ^ 0x36);
            opad[i] = static_cast<u8>(kblock[i] ^ 0x5C);
        }
        Sha1 ctx;
        sha1_init(ctx);
        sha1_update(ctx, ipad, 64);
        sha1_update(ctx, data, data_size);
        u8 inner[20];
        sha1_final(ctx, inner);
        sha1_init(ctx);
        sha1_update(ctx, opad, 64);
        sha1_update(ctx, inner, 20);
        sha1_final(ctx, out);
    }

    void pbkdf2_hmac_sha1(const void* password, size_t password_size,
                          const void* salt, size_t salt_size,
                          u32 iterations, u8* out, size_t out_size) noexcept {
        u32 block_index = 1;
        size_t produced = 0;
        while (produced < out_size) {
            // U1 = HMAC(password, salt || INT32_BE(block_index))
            u8 salt_block[128 + 4];
            const u8* sb = static_cast<const u8*>(salt);
            const size_t take = salt_size < 128 ? salt_size : 128;
            for (size_t i = 0; i < take; ++i) salt_block[i] = sb[i];
            store_be32(salt_block + take, block_index);
            u8 u[20];
            hmac_sha1(password, password_size, salt_block, take + 4, u);
            u8 result[20];
            for (int i = 0; i < 20; ++i) result[i] = u[i];
            for (u32 iter = 1; iter < iterations; ++iter) {
                u8 next[20];
                hmac_sha1(password, password_size, u, 20, next);
                for (int i = 0; i < 20; ++i) {
                    result[i] = static_cast<u8>(result[i] ^ next[i]);
                    u[i] = next[i];
                }
            }
            const size_t remain = out_size - produced;
            const size_t chunk = remain < 20 ? remain : 20;
            for (size_t i = 0; i < chunk; ++i) out[produced + i] = result[i];
            produced += chunk;
            ++block_index;
        }
    }
}
