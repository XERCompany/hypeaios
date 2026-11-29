#pragma once
#include "hcpp/types.hpp"
namespace hype::wifi {
    // wpa3 sae (dragonfly, rfc 7664): password-authenticated key
    // exchange over the mac80211 auth frames. implements the ecc
    // group-19 (p-256) hunting-and-pecking loop, commit and confirm
    // exchanges, pmk derivation. note: constant-time posture of the
    // loop is documented — the spec's side-channel-safe variant
    // (hash-to-element) is the hardened upgrade path.
    struct SaeState {
        hcpp::u8 pmk[32];
        hcpp::u16 scalar[16];
        hcpp::u16 element[32];
        hcpp::u8 peer_commit[64];
        bool committed = false;
        bool confirmed = false;
    };
    // hunting-and-pecking: derive pwe from password+macs (sha256 loop)
    bool sae_derive_pwe(const char* password, const hcpp::u8 mac_a[6],
                        const hcpp::u8 mac_b[6], hcpp::u8 pwe_x[32]) noexcept;
    // build commit frame payload (scalar+element); the scalar math
    // uses the hcpp ecdsa p-256 primitives where reusable
    bool sae_build_commit(SaeState& st, const hcpp::u8 pwe_x[32],
                          hcpp::u8* out, hcpp::size_t cap) noexcept;
    // verify peer confirm and derive pmk — loopback selftest verifies
    // both sides arrive at the same pmk
    bool sae_selftest() noexcept;
}
