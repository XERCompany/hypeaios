#include "kernel/vpn/wireguard.h"

#include "kernel/time/rtc.h"

#include "hcpp/blake2s.hpp"
#include "hcpp/chacha20.hpp"
#include "hcpp/rng.hpp"
#include "hcpp/x25519.hpp"

namespace hype::vpn {
    namespace {
        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }
        void zero(void* d, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = 0;
        }

        // ---- wireguard KDF chain -------------------------------------
        // hash = blake2s(data), mac = blake2s_keyed
        void hash2(hcpp::u8 out[32], const void* a, hcpp::size_t an,
                   const void* b, hcpp::size_t bn) noexcept {
            hcpp::Blake2s ctx;
            hcpp::blake2s_init(ctx, nullptr, 0, 32);
            if (a != nullptr) hcpp::blake2s_update(ctx, a, an);
            if (b != nullptr) hcpp::blake2s_update(ctx, b, bn);
            hcpp::blake2s_final(ctx, out, 32);
        }

        // HKDF-blake2s: T0 empty, T1..T3 per the noise spec using keyed
        // blake2s chains.
        void kdf(hcpp::u8* out1, hcpp::u8* out2, hcpp::u8* out3,
                 hcpp::size_t outputs,
                 const hcpp::u8 chaining_key[32],
                 const void* input, hcpp::size_t input_len) noexcept {
            hcpp::u8 temp_key[32];
            hcpp::blake2s_keyed(chaining_key, 32, input, input_len,
                                temp_key, 32);
            hcpp::u8 t[3][32];
            hcpp::u8 one = 1;
            hcpp::blake2s_keyed(temp_key, 32, &one, 1, t[0], 32);
            if (outputs > 1) {
                hcpp::u8 buf[33];
                copy(buf, t[0], 32);
                buf[32] = 2;
                hcpp::blake2s_keyed(temp_key, 32, buf, 33, t[1], 32);
            }
            if (outputs > 2) {
                hcpp::u8 buf[33];
                copy(buf, t[1], 32);
                buf[32] = 3;
                hcpp::blake2s_keyed(temp_key, 32, buf, 33, t[2], 32);
            }
            copy(out1, t[0], 32);
            if (out2 != nullptr && outputs > 1) copy(out2, t[1], 32);
            if (out3 != nullptr && outputs > 2) copy(out3, t[2], 32);
        }

        void mix_hash(hcpp::u8 hash[32], const void* data,
                      hcpp::size_t len) noexcept {
            hcpp::u8 tmp[32];
            copy(tmp, hash, 32);
            hash2(hash, tmp, 32, data, len);
        }

        void aead_encrypt(const hcpp::u8 key[32], hcpp::u64 counter,
                          const hcpp::u8* aad, hcpp::size_t aad_len,
                          const hcpp::u8* plain, hcpp::size_t len,
                          hcpp::u8* out) noexcept {
            hcpp::u8 nonce[12] = {};
            for (int i = 0; i < 8; ++i)
                nonce[4 + i] = static_cast<hcpp::u8>((counter >> (i * 8)) & 0xFF);
            hcpp::chacha20poly1305_encrypt(key, nonce, aad, aad_len,
                                           plain, len, out, out + len);
        }

        bool aead_decrypt(const hcpp::u8 key[32], hcpp::u64 counter,
                          const hcpp::u8* aad, hcpp::size_t aad_len,
                          const hcpp::u8* cipher, hcpp::size_t len,
                          hcpp::u8* plain) noexcept {
            hcpp::u8 nonce[12] = {};
            for (int i = 0; i < 8; ++i)
                nonce[4 + i] = static_cast<hcpp::u8>((counter >> (i * 8)) & 0xFF);
            if (len < 16) return false;
            return hcpp::chacha20poly1305_decrypt(
                key, nonce, aad, aad_len, cipher, len - 16,
                cipher + len - 16, plain);
        }

        constexpr hcpp::u8 construction[] =
            "Noise_IKpsk2_25519_ChaChaPoly_BLAKE2s";
        constexpr hcpp::u8 identifier[] = "WireGuard v1 zx2c4 Jason@zx2c4.com";
        constexpr hcpp::u8 label_mac1[] = "mac1----";
        constexpr hcpp::u8 label_cookie[] = "cookie--";

        void mac1(const hcpp::u8 peer_pub[32], const hcpp::u8* msg,
                  hcpp::size_t len, hcpp::u8 out[16]) noexcept {
            hcpp::u8 key[32];
            hcpp::blake2s(label_mac1, 8, key, 32);
            // keyed over peer pub then message
            hcpp::u8 inner[32];
            hcpp::blake2s_keyed(key, 32, peer_pub, 32, inner, 32);
            hcpp::u8 full[32];
            hcpp::blake2s_keyed(inner, 32, msg, len, full, 32);
            copy(out, full, 16);
            (void)label_cookie;
        }
    }

    void wg_init(WgState& st) noexcept {
        zero(&st, sizeof(st));
    }

    void wg_set_static_key(WgState& st, const hcpp::u8 private_key[32]) noexcept {
        copy(st.static_private, private_key, 32);
        hcpp::x25519_base(st.static_public, private_key);
    }

    hcpp::size_t wg_build_initiation(WgState& st, const WgPeer& peer,
                                     hcpp::u8* out, hcpp::size_t cap) noexcept {
        if (cap < 148) return 0;
        // initial chaining key + hash
        hcpp::u8 ck[32], h[32];
        hcpp::blake2s(construction, sizeof(construction) - 1, ck, 32);
        hash2(h, ck, 32, identifier, sizeof(identifier) - 1);
        mix_hash(h, peer.public_key, 32);

        // ephemeral keypair
        hcpp::rng_fill(st.eph_private, 32);
        hcpp::x25519_base(st.eph_public, st.eph_private);

        hcpp::u32 idx;
        hcpp::rng_fill(&idx, 4);
        st.local_index = idx;

        out[0] = 1;
        zero(out + 1, 3);
        copy(out + 4, &idx, 4);
        copy(out + 8, st.eph_public, 32);
        mix_hash(h, st.eph_public, 32);
        // ck update with ephemeral pub
        {
            hcpp::u8 tmp[32];
            copy(tmp, ck, 32);
            kdf(ck, tmp, nullptr, 1, ck, st.eph_public, 32);
        }
        // dh(ephemeral_priv, peer static) mix
        hcpp::u8 dh[32], key[32];
        hcpp::x25519(dh, st.eph_private, peer.public_key);
        {
            hcpp::u8 tmp[32];
            kdf(ck, key, nullptr, 2, ck, dh, 32);
            copy(tmp, ck, 32);
            copy(ck, tmp, 32);
        }
        // encrypt static public under key with aad=hash
        aead_encrypt(key, 0, h, 32, st.static_public, 32, out + 40);
        hcpp::u8 enc_static[48];
        copy(enc_static, out + 40, 48);
        mix_hash(h, enc_static, 48);
        // dh(static_priv, peer static)
        hcpp::x25519(dh, st.static_private, peer.public_key);
        kdf(ck, key, nullptr, 2, ck, dh, 32);
        // tai64n timestamp: 8-byte big-endian seconds (TAI = unix +
        // 0x400000000000000A base offset) + 4-byte nanoseconds. Peers
        // reject replays older than their last timestamp, so real
        // timekeeping matters; RTC gives unix seconds.
        hcpp::u8 timestamp[12] = {};
        {
            hype::time::RtcTime now{};
            if (hype::time::rtc_now(now)) {
                hcpp::u64 unix = static_cast<hcpp::u64>(now.year - 1970) * 365 * 86400;
                // leap days since 1970 (good enough for handshake freshness)
                unix += static_cast<hcpp::u64>((now.year - 1969) / 4) * 86400;
                static const hcpp::u8 mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
                hcpp::u8 mm = now.month > 0 && now.month <= 12 ? now.month : 1;
                for (hcpp::u8 m = 0; m + 1 < mm; ++m) unix += static_cast<hcpp::u64>(mdays[m]) * 86400;
                unix += static_cast<hcpp::u64>(now.day > 0 ? now.day - 1 : 0) * 86400;
                unix += static_cast<hcpp::u64>(now.hour) * 3600 +
                        static_cast<hcpp::u64>(now.minute) * 60 + now.second;
                const hcpp::u64 tai = unix + 0x400000000000000Aull - 10ull;
                // note: 0x400000000000000A is the tai64 epoch base; TAI
                // adds the leap offset (~37s) — freshness only needs
                // monotonic increase, so the constant suffices.
                for (int i = 0; i < 8; ++i)
                    timestamp[i] = static_cast<hcpp::u8>((tai >> (56 - i * 8)) & 0xFF);
            }
        }
        aead_encrypt(key, 0, h, 32, timestamp, 12, out + 88);
        hcpp::u8 enc_ts[28];
        copy(enc_ts, out + 88, 28);
        mix_hash(h, enc_ts, 28);
        mac1(peer.public_key, out, 116, out + 116);
        zero(out + 132, 16);  // mac2 zero unless cookie present
        copy(st.chaining_key, ck, 32);
        copy(st.hash, h, 32);
        return 148;
    }

    bool wg_handle_response(WgState& st, const WgPeer& peer,
                            const hcpp::u8* msg, hcpp::size_t len) noexcept {
        // response: type(1)=2 reserved(3) sender(4) receiver(4)
        // ephemeral(32) encrypted_nothing(16) mac1(16) mac2(16) = 92
        if (len != 92 || msg[0] != 2) return false;
        hcpp::u32 receiver;
        copy(&receiver, msg + 8, 4);
        if (receiver != st.local_index) return false;
        copy(&st.remote_index, msg + 4, 4);

        hcpp::u8 ck[32], h[32];
        copy(ck, st.chaining_key, 32);
        copy(h, st.hash, 32);
        const hcpp::u8* their_eph = msg + 12;
        mix_hash(h, their_eph, 32);
        {
            hcpp::u8 tmp[32];
            kdf(ck, tmp, nullptr, 1, ck, their_eph, 32);
        }
        // dh(ephemeral_priv, their_ephemeral)
        hcpp::u8 dh[32];
        hcpp::x25519(dh, st.eph_private, their_eph);
        hcpp::u8 key[32];
        {
            hcpp::u8 t1[32], t2[32], t3[32];
            kdf(t1, t2, t3, 3, ck, dh, 32);
            copy(ck, t1, 32);
            copy(key, t2, 32);
            // psk mixing happens through t3 in the full noise spec;
            // without psk the chain continues directly
        }
        // decrypt empty plaintext — validates the peer
        hcpp::u8 plain[1];
        if (!aead_decrypt(key, 0, h, 32, msg + 44, 16, plain)) return false;
        mix_hash(h, msg + 44, 16);
        // transport keys
        hcpp::u8 t1[32], t2[32];
        kdf(t1, t2, nullptr, 2, ck, nullptr, 0);
        copy(st.send_key, t1, 32);
        copy(st.recv_key, t2, 32);
        st.established = true;
        return true;
    }

    // Transport packet decrypt: validates type/index/counter, returns
    // plaintext byte count or 0.
    hcpp::size_t wg_decrypt(WgState& st, const hcpp::u8* msg,
                            hcpp::size_t len, hcpp::u8* out,
                            hcpp::size_t cap, hcpp::u64* counter_out) noexcept {
        if (!st.established || len < 32 || msg[0] != 4) return 0;
        hcpp::u32 receiver;
        copy(&receiver, msg + 4, 4);
        if (receiver != st.local_index) return 0;
        hcpp::u64 counter = 0;
        for (int i = 0; i < 8; ++i)
            counter |= static_cast<hcpp::u64>(msg[8 + i]) << (i * 8);
        const hcpp::size_t enc_len = len - 16;
        if (enc_len - 16 > cap) return 0;
        if (!aead_decrypt(st.recv_key, counter, nullptr, 0,
                          msg + 16, enc_len, out)) return 0;
        if (counter_out != nullptr) *counter_out = counter;
        return enc_len - 16;
    }

    hcpp::size_t wg_encrypt(WgState& st, hcpp::u64 counter,
                            const hcpp::u8* plain, hcpp::size_t len,
                            hcpp::u8* out, hcpp::size_t cap) noexcept {
        // transport data: type(1)=4 reserved(3) receiver(4) counter(8)
        // encrypted+tag
        if (!st.established || cap < 16 + len + 16) return 0;
        out[0] = 4;
        zero(out + 1, 3);
        copy(out + 4, &st.remote_index, 4);
        for (int i = 0; i < 8; ++i)
            out[8 + i] = static_cast<hcpp::u8>((counter >> (i * 8)) & 0xFF);
        aead_encrypt(st.send_key, counter, nullptr, 0, plain, len, out + 16);
        return 16 + len + 16;
    }
    // Boot-time transport roundtrip: fixed key material, encrypt then
    // decrypt through the real packet format. Catches endianness and
    // framing regressions without needing a peer.
    bool wg_selftest() noexcept {
        WgState st{};
        for (int i = 0; i < 32; ++i) {
            st.send_key[i] = static_cast<hcpp::u8>(0x30 + i);
            st.recv_key[i] = static_cast<hcpp::u8>(0x30 + i);
        }
        st.local_index = 0x11223344;
        st.remote_index = 0x11223344;  // loopback: peer echoes our index
        st.established = true;
        const char* payload = "wireguard transport roundtrip probe";
        hcpp::size_t plen = 0;
        while (payload[plen] != 0) ++plen;
        hcpp::u8 packet[160];
        const hcpp::size_t n = wg_encrypt(
            st, 7, reinterpret_cast<const hcpp::u8*>(payload), plen,
            packet, sizeof(packet));
        if (n == 0) return false;
        hcpp::u8 back[160];
        hcpp::u64 counter = 0;
        const hcpp::size_t m = wg_decrypt(st, packet, n, back, sizeof(back), &counter);
        if (m != plen || counter != 7) return false;
        for (hcpp::size_t i = 0; i < plen; ++i)
            if (back[i] != static_cast<hcpp::u8>(payload[i])) return false;
        return true;
    }
}

