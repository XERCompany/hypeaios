#include "hcpp/blake2s.hpp"

namespace hcpp {
    namespace {
        constexpr u32 iv[8] = {
            0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A,
            0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19,
        };
        constexpr u8 sigma[10][16] = {
            {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
            {14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},
            {11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},
            {7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},
            {9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},
            {2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},
            {12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},
            {13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},
            {6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},
            {10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0},
        };
        inline u32 rotr(u32 v, u32 b) noexcept { return (v >> b) | (v << (32 - b)); }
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

        void compress(Blake2s& ctx, const u8 block[64], bool last) noexcept {
            u32 m[16];
            for (int i = 0; i < 16; ++i) m[i] = load32(block + i * 4);
            u32 v[16];
            for (int i = 0; i < 8; ++i) v[i] = ctx.h[i];
            for (int i = 0; i < 8; ++i) v[i + 8] = iv[i];
            v[12] ^= static_cast<u32>(ctx.count & 0xFFFFFFFF);
            v[13] ^= static_cast<u32>(ctx.count >> 32);
            if (last) v[14] = ~v[14];
            for (int round = 0; round < 10; ++round) {
                const u8* s = sigma[round];
                auto g = [&](int a, int b, int c, int d, u32 x, u32 y) {
                    v[a] = v[a] + v[b] + x;
                    v[d] = rotr(v[d] ^ v[a], 16);
                    v[c] = v[c] + v[d];
                    v[b] = rotr(v[b] ^ v[c], 12);
                    v[a] = v[a] + v[b] + y;
                    v[d] = rotr(v[d] ^ v[a], 8);
                    v[c] = v[c] + v[d];
                    v[b] = rotr(v[b] ^ v[c], 7);
                };
                g(0, 4, 8, 12, m[s[0]], m[s[1]]);
                g(1, 5, 9, 13, m[s[2]], m[s[3]]);
                g(2, 6, 10, 14, m[s[4]], m[s[5]]);
                g(3, 7, 11, 15, m[s[6]], m[s[7]]);
                g(0, 5, 10, 15, m[s[8]], m[s[9]]);
                g(1, 6, 11, 12, m[s[10]], m[s[11]]);
                g(2, 7, 8, 13, m[s[12]], m[s[13]]);
                g(3, 4, 9, 14, m[s[14]], m[s[15]]);
            }
            for (int i = 0; i < 8; ++i) ctx.h[i] ^= v[i] ^ v[i + 8];
        }
    }

    void blake2s_init(Blake2s& ctx, const void* key, size_t key_size,
                      size_t out_size) noexcept {
        for (int i = 0; i < 8; ++i) ctx.h[i] = iv[i];
        ctx.h[0] ^= 0x01010000 ^ (static_cast<u32>(key_size) << 8) ^
                    static_cast<u32>(out_size);
        ctx.count = 0;
        ctx.buf_len = 0;
        if (key != nullptr && key_size != 0) {
            u8 kb[64] = {};
            const u8* k = static_cast<const u8*>(key);
            for (size_t i = 0; i < key_size && i < 32; ++i) kb[i] = k[i];
            blake2s_update(ctx, kb, 64);
        }
    }

    void blake2s_update(Blake2s& ctx, const void* data, size_t size) noexcept {
        const u8* p = static_cast<const u8*>(data);
        while (size != 0) {
            if (ctx.buf_len == 64) {
                ctx.count += 64;
                compress(ctx, ctx.buf, false);
                ctx.buf_len = 0;
            }
            const size_t take = size < 64 - ctx.buf_len ? size : 64 - ctx.buf_len;
            for (size_t i = 0; i < take; ++i) ctx.buf[ctx.buf_len + i] = p[i];
            ctx.buf_len += take;
            p += take;
            size -= take;
        }
    }

    void blake2s_final(Blake2s& ctx, u8* out, size_t out_size) noexcept {
        ctx.count += ctx.buf_len;
        for (size_t i = ctx.buf_len; i < 64; ++i) ctx.buf[i] = 0;
        compress(ctx, ctx.buf, true);
        u8 full[32];
        for (int i = 0; i < 8; ++i) store32(full + i * 4, ctx.h[i]);
        for (size_t i = 0; i < out_size && i < 32; ++i) out[i] = full[i];
    }

    void blake2s(const void* data, size_t size, u8* out,
                 size_t out_size) noexcept {
        Blake2s ctx;
        blake2s_init(ctx, nullptr, 0, out_size);
        blake2s_update(ctx, data, size);
        blake2s_final(ctx, out, out_size);
    }

    void blake2s_keyed(const void* key, size_t key_size, const void* data,
                       size_t size, u8* out, size_t out_size) noexcept {
        Blake2s ctx;
        blake2s_init(ctx, key, key_size, out_size);
        blake2s_update(ctx, data, size);
        blake2s_final(ctx, out, out_size);
    }
}
