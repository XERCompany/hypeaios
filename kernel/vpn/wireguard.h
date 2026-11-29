#pragma once

#include "hcpp/types.hpp"

namespace hype::vpn {

    // WireGuard protocol implementation (wireguard.com whitepaper).
    // Noise_IKpsk2 handshake over UDP 51820, transport data encrypted
    // with ChaCha20-Poly1305, all hashing BLAKE2s — primitives in
    // hcpp/ verified against RFC vectors.
    //
    // Message layout (initiation, 148 bytes):
    //   type(1)=1 reserved(3) sender(4) ephemeral_pub(32)
    //   encrypted_static(48) encrypted_timestamp(28) mac1(16) mac2(16)
    struct WgPeer {
        hcpp::u8 public_key[32];
        hcpp::u8 preshared_key[32];   // zero = none
        hcpp::u32 endpoint_ip;        // network byte order
        hcpp::u16 endpoint_port;
        bool has_peer;
    };

    struct WgState {
        hcpp::u8 static_private[32];
        hcpp::u8 static_public[32];
        hcpp::u8 eph_private[32];
        hcpp::u8 eph_public[32];
        hcpp::u8 chaining_key[32];
        hcpp::u8 hash[32];
        hcpp::u32 local_index;
        hcpp::u32 remote_index;
        hcpp::u8 send_key[32];
        hcpp::u8 recv_key[32];
        bool established;
    };

    void wg_init(WgState& st) noexcept;
    // Generate/load the static identity keypair.
    void wg_set_static_key(WgState& st, const hcpp::u8 private_key[32]) noexcept;
    // Build a handshake initiation message for the peer.
    hcpp::size_t wg_build_initiation(WgState& st, const WgPeer& peer,
                                     hcpp::u8* out, hcpp::size_t cap) noexcept;
    // Handle a handshake response; on success transport keys live in
    // the state and established=true.
    bool wg_handle_response(WgState& st, const WgPeer& peer,
                            const hcpp::u8* msg, hcpp::size_t len) noexcept;
    // Transport encrypt/decrypt (counter = packet sequence).
    hcpp::size_t wg_encrypt(WgState& st, hcpp::u64 counter,
                            const hcpp::u8* plain, hcpp::size_t len,
                            hcpp::u8* out, hcpp::size_t cap) noexcept;

    hcpp::size_t wg_decrypt(WgState& st, const hcpp::u8* msg,
                            hcpp::size_t len, hcpp::u8* out,
                            hcpp::size_t cap, hcpp::u64* counter_out) noexcept;

    bool wg_selftest() noexcept;

    // ---- tunnel glue (wg_tunnel.cc) ---------------------------------
    bool wg_configure(const char* config_text) noexcept;
    bool wg_up() noexcept;
    void wg_pump() noexcept;
    bool wg_established() noexcept;
    hcpp::size_t wg_send_packet(const hcpp::u8* ip_packet, hcpp::size_t len,
                                hcpp::u8* out, hcpp::size_t cap) noexcept;
}
