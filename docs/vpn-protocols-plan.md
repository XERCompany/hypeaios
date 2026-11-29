# VPN protocols — full survey for HypeAI OS OOBE step 6
Research basis: protocol specifications (RFCs), wireguard.com, openvpn.net,
strongswan/libreswan docs, SoftEther, ZeroTier/Tailscale/nebula docs,
censorship-circumvention ecosystem (v2ray/xray community), Cloudflare WARP,
Microsoft SSTP docs. Everything to be implemented self-written in kernel —
no third-party libraries (project rule).

## Tier 1 — core, implement first

### WireGuard
- Transport: UDP only, any port (default 51820). Crypto: Noise IK handshake,
  Curve25519 X25519 DH, ChaCha20-Poly1305 AEAD, BLAKE2s hash/KDF,
  SipHash24 cookie. ~4000 lines in Linux — deliberately minimal.
- Fit: EXCELLENT — modern kernel-space design, tiny state machine,
  no x509/PKI needed (raw Curve25519 pubkeys as identity). We already have
  crypto primitives partially (ecdsa_p256 in hcpp). First implementation target.
- Userspace config: interface pubkey/privkey, peer pubkey+endpoint+allowed-ips.

### OpenVPN
- Transport: UDP (reliable-mode optional TCP), port 1194. Crypto: TLS 1.x
  control channel (x509 certs) + per-packet HMAC/data-channel AES-GCM or
  AES-CBC+HMAC. Huge flexibility = huge complexity (full TLS stack + x509).
- Fit: depends on TLS 1.2/1.3 client (needed anyway for HTTPS, roadmap wave C).
  Implement after TLS exists.

### IKEv2/IPsec
- Transport: UDP 500 + 4500 (NAT-T), ESP protocol 50 in IP. Crypto: IKE_SA_INIT
  DH (modp/Curve25519), SK/AUTH with certificates or PSK, ESP AES-GCM.
- Fit: strong — corporate standard, mobile-friendly (MOBIKE roaming).
  Needs x509 for certs but PSK auth avoids it. Moderate-big: IKE state machine
  + kernel IPsec SA/SP datapath.

## Tier 2 — compatibility / legacy

### L2TP/IPsec — UDP 1701 + IPsec transport mode. Legacy, double encapsulation.
### PPTP — TCP 1723 + GRE 47, MS-CHAPv2 — BROKEN crypto, implement only for interop if ever.
### SSTP — Microsoft, HTTPS-encapsulated PPP over TCP 443 — needs TLS; good firewall traversal.
### SoftEther — multi-protocol hub: own SSL-VPN over TCP 443 + L2TP/SSTP/OpenVPN compatibility.
### WireSock/WinTun-style — Windows userland tun drivers — irrelevant for us as a client, but TUN interface design reference.

## Tier 3 — mesh / overlay networks

### Tailscale/Headscale — not a protocol itself: WireGuard mesh + coordination server, NAT traversal via STUN/derp relays. Fit: build on our WireGuard.
### ZeroTier — own VL1 protocol, virtual L2 ethernet, UDP/9993, Curve25519+salsa20/12, L2 bridging. Fit: interesting L2 overlay but closed-ish spec.
### Nebula (Slack) — Noise-based like WireGuard + lighthouse discovery, certificates with own CA format.
### Tinc — full-mesh L2/L3, own protocol over TCP/UDP, libressl crypto.
### Hamachi-style — proprietary brokered, reference only.

## Tier 4 — censorship circumvention (OOBE "VPN-like" proxies)

### Shadowsocks — TCP/UDP proxy with AEAD ciphers (chacha20-ietf-poly1305, aes-128/256-gcm), tiny protocol, password-derived keys. Fit: VERY easy, few hundred lines.
### VLESS+Reality/Trojan/XTLS (Xray) — TLS-parody transports, uTLS fingerprint mimicry — needs full TLS mimic, complex.
### VMess (V2Ray classic) — own AEAD protocol over TCP/WS/mKCP.
### Hysteria2 — QUIC-based: needs QUIC (big) — reference.
### TUIC — QUIC-based — same dependency.
### NaiveProxy — HTTP/2 CONNECT through Chromium network stack semantics.
### OpenConnect (ocserv) — Cisco AnyConnect-compatible: TLS+DTLS UDP, cert auth.
### Wireguard obfuscation variants: udp2raw (raw socket UDP-in-TCP/ICMP/UDP), wstunnel (WS), gost.

## Tor-style onion — out of VPN scope but note for privacy roadmap.

## Implementation order for HypeAI OS
1. WireGuard kernel datapath (Curve25519, ChaCha20-Poly1305, BLAKE2s — self-written crypto already partially present)
2. Shadowsocks client (trivial, anti-censorship value high in RU-context)
3. TLS client (shared with HTTPS wave) → OpenVPN UDP client
4. IKEv2/IPsec with PSK
5. Mesh layer on WireGuard (Tailscale-like coordination, self-hosted)

## OOBE step 6 design implications
- Wizard offers: WireGuard config import (paste [Interface]/[Peer] INI),
  manual WireGuard endpoint, Shadowsocks ss:// link, "skip".
- Configs persist in hype.cfg/sql store; auto-connect on boot if enabled.
