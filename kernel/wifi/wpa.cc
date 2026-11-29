#include "kernel/wifi/wpa.h"

#include "hcpp/rng.hpp"
#include "hcpp/sha1.hpp"

namespace hype::wifi {
    namespace {
        inline hcpp::u16 load_be16(const hcpp::u8* p) noexcept {
            return static_cast<hcpp::u16>((p[0] << 8) | p[1]);
        }
        inline void store_be16(hcpp::u8* p, hcpp::u16 v) noexcept {
            p[0] = static_cast<hcpp::u8>((v >> 8) & 0xFF);
            p[1] = static_cast<hcpp::u8>(v & 0xFF);
        }
        int cmp6(const hcpp::u8* a, const hcpp::u8* b) noexcept {
            for (int i = 0; i < 6; ++i) {
                if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
            }
            return 0;
        }
        int cmp32(const hcpp::u8* a, const hcpp::u8* b) noexcept {
            for (int i = 0; i < 32; ++i) {
                if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
            }
            return 0;
        }
        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }
        void zero(void* d, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = 0;
        }

        // PRF-n per 802.11i: HMAC-SHA1 counter expansion over
        // label || 0x00 || data || counter.
        void prf(const hcpp::u8* key, hcpp::size_t key_len,
                 const char* label, const hcpp::u8* data, hcpp::size_t data_len,
                 hcpp::u8* out, hcpp::size_t out_len) noexcept {
            hcpp::u8 buf[160];
            hcpp::size_t bl = 0;
            for (const char* p = label; *p != '\0'; ++p)
                buf[bl++] = static_cast<hcpp::u8>(*p);
            buf[bl++] = 0;
            for (hcpp::size_t i = 0; i < data_len && bl + data_len < sizeof(buf) - 1; ++i)
                buf[bl++] = data[i];
            hcpp::size_t produced = 0;
            hcpp::u8 counter = 0;
            while (produced < out_len) {
                buf[bl] = counter++;
                hcpp::u8 digest[20];
                hcpp::hmac_sha1(key, key_len, buf, bl + 1, digest);
                const hcpp::size_t take =
                    out_len - produced < 20 ? out_len - produced : 20;
                copy(out + produced, digest, take);
                produced += take;
            }
        }

        void derive_ptk(WpaHandshake& hs) noexcept {
            // data = min(AA,SA)||max(AA,SA)||min(ANonce,SNonce)||max(...)
            hcpp::u8 data[76];
            const bool aa_first = cmp6(hs.aa, hs.sa) < 0;
            copy(data, aa_first ? hs.aa : hs.sa, 6);
            copy(data + 6, aa_first ? hs.sa : hs.aa, 6);
            const bool an_first = cmp32(hs.anonce, hs.snonce) < 0;
            copy(data + 12, an_first ? hs.anonce : hs.snonce, 32);
            copy(data + 44, an_first ? hs.snonce : hs.anonce, 32);
            prf(hs.pmk, 32, "Pairwise key expansion", data, 76, hs.ptk, 64);
        }

        // EAPOL-Key frame layout (WPA2, key descriptor type 2):
        // [0] version [1] type=3(key) [2:4] length
        // [4] descriptor_type [5:7] key_info [7:9] key_length
        // [9:17] replay_counter [17:49] nonce [49:65] key_iv
        // [65:73] key_rsc [73:81] key_id [81:97] mic [97:99] data_len
        constexpr hcpp::size_t kNonceOff = 17;
        constexpr hcpp::size_t kMicOff = 81;
        constexpr hcpp::size_t kHdrLen = 99;

        hcpp::size_t build_eapol_key(WpaHandshake& hs, hcpp::u8* out,
                                     hcpp::size_t cap, hcpp::u16 key_info,
                                     const hcpp::u8* nonce,
                                     bool with_mic) noexcept {
            if (cap < kHdrLen + 4 + 22) return 0;  // hdr + eapol hdr + rsn ie
            // EAPOL header
            out[0] = 2;   // version 2
            out[1] = 3;   // type: key
            const hcpp::u16 body_len = static_cast<hcpp::u16>(kHdrLen - 4 + 22);
            store_be16(out + 2, body_len);
            hcpp::u8* k = out + 4;
            k[0] = 2;  // descriptor type: RSN
            store_be16(k + 1, key_info);
            store_be16(k + 3, 16);  // key length
            zero(k + 5, 8);         // replay counter (simplified)
            copy(k + 9, nonce, 32);
            zero(k + 41, 16 + 8 + 8);  // iv + rsc + id
            zero(k + 65, 16);          // mic placeholder
            // key data: RSN IE matching the association (simplified
            // fixed CCMP-PSK suite)
            static const hcpp::u8 rsn_ie[22] = {
                0x30, 0x14, 0x01, 0x00,
                0x00, 0x0F, 0xAC, 0x04,  // group: CCMP
                0x01, 0x00,
                0x00, 0x0F, 0xAC, 0x04,  // pairwise: CCMP
                0x01, 0x00,
                0x00, 0x0F, 0xAC, 0x02,  // akm: PSK
                0x00, 0x00,
            };
            store_be16(k + 93, sizeof(rsn_ie));
            copy(k + 95, rsn_ie, sizeof(rsn_ie));
            const hcpp::size_t total = 4 + 95 + sizeof(rsn_ie);
            if (with_mic) {
                // MIC = HMAC-SHA1(KCK, frame)[0:16] — WPA2 uses full
                // HMAC-SHA1 truncated for the AES-CMAC-less path.
                hcpp::u8 mic_full[20];
                hcpp::hmac_sha1(hs.ptk, 16, out, total, mic_full);
                copy(k + 65, mic_full, 16);
            }
            return total;
        }
    }

    void wpa_derive_pmk(WpaHandshake& hs, const char* passphrase,
                        const char* ssid) noexcept {
        hcpp::size_t pl = 0, sl = 0;
        while (passphrase[pl] != '\0') ++pl;
        while (ssid[sl] != '\0') ++sl;
        hcpp::pbkdf2_hmac_sha1(passphrase, pl, ssid, sl, 4096, hs.pmk, 32);
        hs.pmk_ready = true;
        hs.state = 0;
    }

    void wpa_begin(WpaHandshake& hs, const hcpp::u8* ap_mac,
                   const hcpp::u8* our_mac) noexcept {
        copy(hs.aa, ap_mac, 6);
        copy(hs.sa, our_mac, 6);
        hcpp::u8 rnd[32];
        hcpp::rng_fill(rnd, sizeof(rnd));
        copy(hs.snonce, rnd, 32);
        hs.state = 0;
    }

    bool wpa_handle_m1(WpaHandshake& hs, const hcpp::u8* eapol,
                       hcpp::size_t len) noexcept {
        if (len < kHdrLen + 4 || !hs.pmk_ready) return false;
        copy(hs.anonce, eapol + 4 + (kNonceOff - 4), 32);
        derive_ptk(hs);
        hs.state = 1;
        return true;
    }

    hcpp::size_t wpa_build_m2(WpaHandshake& hs, hcpp::u8* out,
                              hcpp::size_t cap) noexcept {
        if (hs.state != 1) return 0;
        // key_info: key mic set, secure, pairwise — simplified constant
        const hcpp::size_t n = build_eapol_key(hs, out, cap, 0x010A, hs.snonce, true);
        if (n != 0) hs.state = 2;
        return n;
    }

    bool wpa_handle_m3(WpaHandshake& hs, const hcpp::u8* eapol,
                       hcpp::size_t len) noexcept {
        if (len < kHdrLen + 4 || hs.state < 2) return false;
        // MIC validation: zero the mic field, recompute over the frame.
        hcpp::u8 copybuf[512];
        if (len > sizeof(copybuf)) return false;
        copy(copybuf, eapol, len);
        const hcpp::u8* mic_in = eapol + 4 + (kMicOff - 4);
        zero(copybuf + 4 + (kMicOff - 4), 16);
        hcpp::u8 mic_full[20];
        hcpp::hmac_sha1(hs.ptk, 16, copybuf, len, mic_full);
        for (int i = 0; i < 16; ++i) {
            if (mic_full[i] != mic_in[i]) return false;
        }
        hs.state = 3;
        return true;
    }

    hcpp::size_t wpa_build_m4(WpaHandshake& hs, hcpp::u8* out,
                              hcpp::size_t cap) noexcept {
        if (hs.state != 3) return 0;
        static const hcpp::u8 zero_nonce[32] = {};
        const hcpp::size_t n = build_eapol_key(hs, out, cap, 0x010A, zero_nonce, true);
        if (n != 0) hs.state = 4;
        return n;
    }
}
