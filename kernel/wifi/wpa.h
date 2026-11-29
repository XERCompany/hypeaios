#pragma once

#include "hcpp/types.hpp"

namespace hype::wifi {

    // WPA2-PSK 4-way handshake (IEEE 802.11i). The chain:
    //   PMK  = PBKDF2-HMAC-SHA1(passphrase, ssid, 4096, 32)
    //   PTK  = PRF-512(PMK, "Pairwise key expansion",
    //          min(AA,SA)||max(AA,SA)||min(ANonce,SNonce)||max(...))
    //   KCK  = PTK[0:16]  — EAPOL key MIC key
    //   KEK  = PTK[16:32] — key encryption key
    //   TK   = PTK[32:48] — temporal key (CCMP)
    // MIC of message 2/4 proves both sides hold the same PMK.
    struct WpaHandshake {
        hcpp::u8 pmk[32];
        hcpp::u8 ptk[64];
        hcpp::u8 anonce[32];
        hcpp::u8 snonce[32];
        hcpp::u8 aa[6];   // authenticator (AP) mac
        hcpp::u8 sa[6];   // supplicant (us) mac
        hcpp::u8 state;   // 0=idle 1=got-m1 2=sent-m2 3=got-m3 4=done
        bool pmk_ready;
    };

    // Derive the PMK from passphrase+ssid (4096 PBKDF2 iterations —
    // slow on TCG, a few hundred ms on real silicon).
    void wpa_derive_pmk(WpaHandshake& hs, const char* passphrase,
                        const char* ssid) noexcept;

    // Fill snonce from the kernel RNG and mark ready for M1.
    void wpa_begin(WpaHandshake& hs, const hcpp::u8* ap_mac,
                   const hcpp::u8* our_mac) noexcept;

    // Parse EAPOL-Key message 1 (or 3): extract ANonce, advance state.
    bool wpa_handle_m1(WpaHandshake& hs, const hcpp::u8* eapol,
                       hcpp::size_t len) noexcept;

    // Build EAPOL-Key message 2: our SNonce + MIC over the frame.
    hcpp::size_t wpa_build_m2(WpaHandshake& hs, hcpp::u8* out,
                              hcpp::size_t cap) noexcept;

    // Validate M3 MIC, install keys conceptually, build M4 ack.
    bool wpa_handle_m3(WpaHandshake& hs, const hcpp::u8* eapol,
                       hcpp::size_t len) noexcept;
    hcpp::size_t wpa_build_m4(WpaHandshake& hs, hcpp::u8* out,
                              hcpp::size_t cap) noexcept;
}
