#include "opp.h"
#include "kernel/serial.hpp"

namespace hype::bt {

    namespace {
        hcpp::size_t astrlen(const char* s) noexcept {
            hcpp::size_t n = 0;
            while (s[n] != '\0') ++n;
            return n;
        }
    }

    bool opp_push(ObexTransport& t, const char* name_utf8,
                  const char* mime_ascii,
                  const hcpp::u8* body, hcpp::size_t body_len) noexcept {
        ObexSession s;
        if (!obex_connect(s, t, opp_uuid::object_push,
                          sizeof(opp_uuid::object_push)))
            return false;
        // mime strings are null-terminated ascii per opp usage
        hcpp::u8 mimebuf[64];
        hcpp::size_t mlen = 0;
        if (mime_ascii != nullptr) {
            mlen = astrlen(mime_ascii);
            if (mlen + 1 > sizeof(mimebuf)) mlen = sizeof(mimebuf) - 1;
            for (hcpp::size_t i = 0; i < mlen; ++i)
                mimebuf[i] = static_cast<hcpp::u8>(mime_ascii[i]);
            mimebuf[mlen++] = 0;
        }
        const bool ok = obex_put_object(s, t, name_utf8,
                                        mime_ascii != nullptr ? mimebuf : nullptr,
                                        mlen, body, body_len);
        obex_disconnect(s, t);
        return ok;
    }

    bool opp_server_handle(ObexTransport& t, OppRxState& st,
                           const hcpp::u8* packet, hcpp::size_t len) noexcept {
        ObexPacketView pkt;
        if (!obex_parse(packet, len, pkt)) return false;
        const hcpp::u8 op = pkt.opcode;

        hcpp::u8 rspbuf[32];
        ObexWriter w;

        if ((op & 0x7F) == (obex_op::connect & 0x7F)) {
            // answer connect success echoing version/flags/maxpkt
            obex_begin(w, rspbuf, sizeof(rspbuf), obex_rsp::success);
            const hcpp::u8 fixed[4] = {0x10, 0x00, 0x02, 0x00};
            for (hcpp::size_t i = 0; i < 4; ++i) rspbuf[w.len++] = fixed[i];
            t.send(rspbuf, obex_finish(w), t.user);
            st.complete = false;
            st.body_len = 0;
            return false;
        }
        if ((op & 0x7F) == (obex_op::put & 0x7F) ||
            op == obex_op::put || op == obex_op::put_final) {
            // walk headers, gather name/body/length
            hcpp::size_t cur = 3;
            hcpp::u8 tag;
            const hcpp::u8* val;
            hcpp::size_t vlen;
            while (obex_next_header(pkt, cur, tag, val, vlen)) {
                if (tag == obex_hdr::name) {
                    // ucs-2be to ascii low bytes
                    hcpp::size_t out = 0;
                    for (hcpp::size_t i = 0; i + 1 < vlen && out + 1 < sizeof(st.name);
                         i += 2) {
                        if (val[i] == 0 && val[i + 1] == 0) break;
                        st.name[out++] = static_cast<char>(val[i + 1]);
                    }
                    st.name[out] = '\0';
                    st.name_len = out;
                } else if (tag == obex_hdr::length && vlen == 4) {
                    st.declared_len = (val[0] << 24) | (val[1] << 16) |
                                      (val[2] << 8) | val[3];
                } else if (tag == obex_hdr::body || tag == obex_hdr::end_body) {
                    if (st.body_len + vlen <= sizeof(st.body)) {
                        for (hcpp::size_t i = 0; i < vlen; ++i)
                            st.body[st.body_len + i] = val[i];
                        st.body_len += vlen;
                    }
                    if (tag == obex_hdr::end_body) st.complete = true;
                }
            }
            const bool fin = (op & obex_op::final_bit) != 0;
            obex_begin(w, rspbuf, sizeof(rspbuf),
                       fin ? obex_rsp::success : obex_rsp::continue_);
            t.send(rspbuf, obex_finish(w), t.user);
            return fin && st.complete;
        }
        if ((op & 0x7F) == (obex_op::disconnect & 0x7F)) {
            obex_begin(w, rspbuf, sizeof(rspbuf), obex_rsp::success);
            t.send(rspbuf, obex_finish(w), t.user);
            return false;
        }
        // unsupported opcode — bad request
        obex_begin(w, rspbuf, sizeof(rspbuf), obex_rsp::bad_req);
        t.send(rspbuf, obex_finish(w), t.user);
        return false;
    }

    namespace {
        // loopback transport pair for the selftest: client writes go
        // into the server handler, server replies feed the client recv
        struct Loopback {
            hcpp::u8 to_server[600];
            hcpp::size_t to_server_len = 0;
            hcpp::u8 to_client[600];
            hcpp::size_t to_client_len = 0;
            OppRxState server;
            ObexTransport server_t;
            bool server_ready = false;
        };

        bool lb_send(const hcpp::u8* data, hcpp::size_t len, void* user) {
            Loopback& lb = *static_cast<Loopback*>(user);
            if (!lb.server_ready) {
                // first call wires the loopback: server uses the same
                // struct — the server transport replies into to_client
                lb.server_ready = true;
            }
            if (len > sizeof(lb.to_server)) return false;
            for (hcpp::size_t i = 0; i < len; ++i) lb.to_server[i] = data[i];
            lb.to_server_len = len;
            return true;
        }

        bool lb_server_send(const hcpp::u8* data, hcpp::size_t len, void* user) {
            Loopback& lb = *static_cast<Loopback*>(user);
            if (len > sizeof(lb.to_client)) return false;
            for (hcpp::size_t i = 0; i < len; ++i) lb.to_client[i] = data[i];
            lb.to_client_len = len;
            return true;
        }

        hcpp::size_t lb_recv(hcpp::u8* buf, hcpp::size_t cap, void* user) {
            Loopback& lb = *static_cast<Loopback*>(user);
            // run the server over the pending client packet, then hand
            // back whatever the server answered
            ObexTransport st{lb_server_send, nullptr, user};
            opp_server_handle(st, lb.server, lb.to_server, lb.to_server_len);
            hcpp::size_t n = lb.to_client_len;
            if (n > cap) n = cap;
            for (hcpp::size_t i = 0; i < n; ++i) buf[i] = lb.to_client[i];
            lb.to_client_len = 0;
            return n;
        }
    }

    void opp_selftest() noexcept {
        Loopback lb{};
        ObexTransport client{lb_send, lb_recv, &lb};
        const hcpp::u8 obj[] = {'h', 'y', 'p', 'e', 'a', 'i'};
        const bool ok = opp_push(client, "note.txt", "text/plain",
                                 obj, sizeof(obj));
        const bool landed = ok && lb.server.complete &&
                            lb.server.body_len == sizeof(obj) &&
                            lb.server.body[0] == 'h';
        serial::write(landed ? "opp selftest=ok\r\n" : "opp selftest=fail\r\n");
    }
}
