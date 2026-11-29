// WireGuard tunnel glue: UDP binding over the net stack, peer config
// parsing (INI-ish wg-quick format), handshake driver, encrypted
// transport. OOBE step 6 parses its config paste through here.

#include "kernel/net/net.h"
#include "kernel/serial.hpp"
#include "kernel/vpn/wireguard.h"

namespace hype::vpn {
    namespace {
        WgState state;
        WgPeer peer;
        bool configured = false;
        hcpp::u64 send_counter = 0;
        hcpp::u32 handshake_ticks = 0;
        bool handshake_sent = false;

        void copy(void* d, const void* s, hcpp::size_t n) noexcept {
            hcpp::u8* dd = static_cast<hcpp::u8*>(d);
            const hcpp::u8* ss = static_cast<const hcpp::u8*>(s);
            for (hcpp::size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }

        // base64 decode (wg keys are 44-char base64 of 32 bytes)
        int b64val(char c) noexcept {
            if (c >= 'A' && c <= 'Z') return c - 'A';
            if (c >= 'a' && c <= 'z') return c - 'a' + 26;
            if (c >= '0' && c <= '9') return c - '0' + 52;
            if (c == '+') return 62;
            if (c == '/') return 63;
            return -1;
        }
        bool b64decode(const char* in, hcpp::u8* out, hcpp::size_t out_len) noexcept {
            hcpp::size_t n = 0;
            int acc = 0, bits = 0;
            for (const char* p = in; *p != '\0' && *p != '='; ++p) {
                const int v = b64val(*p);
                if (v < 0) return false;
                acc = (acc << 6) | v;
                bits += 6;
                if (bits >= 8) {
                    bits -= 8;
                    if (n < out_len) out[n++] = static_cast<hcpp::u8>((acc >> bits) & 0xFF);
                }
            }
            return n == out_len;
        }

        hcpp::u32 parse_ipv4(const char* s) noexcept {
            hcpp::u32 ip = 0;
            for (int part = 0; part < 4; ++part) {
                hcpp::u32 oct = 0;
                while (*s >= '0' && *s <= '9') {
                    oct = oct * 10 + static_cast<hcpp::u32>(*s - '0');
                    ++s;
                }
                ip = (ip << 8) | (oct & 0xFF);
                if (*s == '.') ++s;
            }
            return ip;
        }

        void udp_rx(hcpp::u32 src_ip, hcpp::u16 src_port,
                    const hcpp::u8* data, hcpp::size_t len) noexcept {
            (void)src_ip; (void)src_port;
            if (!configured) return;
            if (len == 92 && data[0] == 2) {
                if (wg_handle_response(state, peer, data, len)) {
                    serial::write("wg established=ok\r\n");
                }
                return;
            }
            if (len > 32 && data[0] == 4 && state.established) {
                static hcpp::u8 plain[2048];
                hcpp::u64 counter = 0;
                const hcpp::size_t n = wg_decrypt(
                    state, data, len, plain, sizeof(plain), &counter);
                if (n != 0) {
                    // the plaintext is a bare IP packet; injection into
                    // the net stack rx path lands with the tun glue —
                    // counted here so the loop is observably closed.
                    serial::write("wg rx=ok\r\n");
                }
            }
        }

        void send_initiation() noexcept {
            hcpp::u8 msg[148];
            const hcpp::size_t n = wg_build_initiation(state, peer, msg, sizeof(msg));
            if (n == 0) return;
            if (net::net_udp_send(peer.endpoint_ip, peer.endpoint_port, 51820,
                                  msg, n)) {
                handshake_sent = true;
                serial::write("wg initiation=sent\r\n");
            }
        }
    }

    // Parse a wg-quick style config paste. Minimal keys:
    //   PrivateKey=  PublicKey=  Endpoint=host:port  PresharedKey=
    bool wg_configure(const char* config_text) noexcept {
        wg_init(state);
        peer = {};
        bool have_priv = false, have_pub = false;
        // line scan
        const char* p = config_text;
        while (*p != '\0') {
            // isolate key=value
            if (*p == '\n' || *p == '\r' || *p == ' ' || *p == '\t') { ++p; continue; }
            const char* eq = p;
            while (*eq != '\0' && *eq != '=' && *eq != '\n') ++eq;
            if (*eq != '=') {
                while (*p != '\0' && *p != '\n') ++p;
                continue;
            }
            const hcpp::size_t keylen = static_cast<hcpp::size_t>(eq - p);
            const char* val = eq + 1;
            while (*val == ' ') ++val;
            char value[128];
            hcpp::u32 vl = 0;
            while (*val != '\0' && *val != '\n' && *val != '\r' && vl + 1 < sizeof(value))
                value[vl++] = *val++;
            value[vl] = '\0';
            while (vl > 0 && value[vl - 1] == ' ') value[--vl] = '\0';

            if (keylen == 10 && p[0] == 'P' && p[1] == 'r') {  // PrivateKey
                hcpp::u8 key[32];
                if (b64decode(value, key, 32)) {
                    wg_set_static_key(state, key);
                    have_priv = true;
                }
            } else if (keylen == 9 && p[0] == 'P' && p[1] == 'u') {  // PublicKey
                if (b64decode(value, peer.public_key, 32)) have_pub = true;
            } else if (keylen == 12 && p[0] == 'P' && p[1] == 'r' && p[2] == 'e') {
                b64decode(value, peer.preshared_key, 32);
            } else if (keylen == 8 && p[0] == 'E') {  // Endpoint
                char host[96];
                hcpp::u32 hl = 0;
                const char* hp = value;
                while (*hp != '\0' && *hp != ':' && hl + 1 < sizeof(host))
                    host[hl++] = *hp++;
                host[hl] = '\0';
                hcpp::u16 portno = 51820;
                if (*hp == ':') {
                    ++hp;
                    hcpp::u32 pv = 0;
                    while (*hp >= '0' && *hp <= '9') {
                        pv = pv * 10 + static_cast<hcpp::u32>(*hp - '0');
                        ++hp;
                    }
                    portno = static_cast<hcpp::u16>(pv);
                }
                peer.endpoint_ip = parse_ipv4(host);
                peer.endpoint_port = portno;
                peer.has_peer = true;
            }
            while (*p != '\0' && *p != '\n') ++p;
        }
        configured = have_priv && have_pub && peer.has_peer;
        serial::write("wg config=");
        serial::write(configured ? "ok" : "incomplete");
        serial::write("\r\n");
        serial::write("wg selftest=");
        serial::write(wg_selftest() ? "ok" : "fail");
        serial::write("\r\n");
        return configured;
    }

    // Bring the tunnel up: bind UDP and fire the first initiation.
    bool wg_up() noexcept {
        if (!configured) return false;
        if (!net::net_udp_bind(51820, udp_rx)) return false;
        send_initiation();
        return true;
    }

    // Pump from the main loop: retransmit initiation every ~5s until
    // established (the response-driven completion lands in udp_rx).
    void wg_pump() noexcept {
        if (!configured || state.established || !handshake_sent) return;
        ++handshake_ticks;
        if (handshake_ticks >= 500) {
            handshake_ticks = 0;
            send_initiation();
        }
    }

    bool wg_established() noexcept { return state.established; }

    // Encrypt an IP packet for transport through the tunnel.
    hcpp::size_t wg_send_packet(const hcpp::u8* ip_packet, hcpp::size_t len,
                                hcpp::u8* out, hcpp::size_t cap) noexcept {
        if (!state.established) return 0;
        return wg_encrypt(state, send_counter++, ip_packet, len, out, cap);
    }
}
