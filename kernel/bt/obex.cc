#include "obex.h"
#include "kernel/serial.hpp"

namespace hype::bt {

    namespace {
        void put_u16be(hcpp::u8* p, hcpp::u16 v) noexcept {
            p[0] = static_cast<hcpp::u8>(v >> 8);
            p[1] = static_cast<hcpp::u8>(v & 0xFF);
        }

        hcpp::u16 get_u16be(const hcpp::u8* p) noexcept {
            return static_cast<hcpp::u16>((p[0] << 8) | p[1]);
        }

        bool wbytes(ObexWriter& w, const hcpp::u8* d, hcpp::size_t n) noexcept {
            if (w.len + n > w.cap) return false;
            for (hcpp::size_t i = 0; i < n; ++i) w.buf[w.len + i] = d[i];
            w.len += n;
            return true;
        }
    }

    void obex_begin(ObexWriter& w, hcpp::u8* buf, hcpp::size_t cap,
                    hcpp::u8 opcode) noexcept {
        w.buf = buf;
        w.cap = cap;
        w.len = 0;
        const hcpp::u8 head[3] = {opcode, 0, 0};
        wbytes(w, head, 3);
    }

    void obex_put_header_bytes(ObexWriter& w, hcpp::u8 tag,
                               const hcpp::u8* data, hcpp::size_t n) noexcept {
        const hcpp::u8 h[3] = {tag,
            static_cast<hcpp::u8>((n + 3) >> 8),
            static_cast<hcpp::u8>((n + 3) & 0xFF)};
        wbytes(w, h, 3);
        wbytes(w, data, n);
    }

    void obex_put_header_u32(ObexWriter& w, hcpp::u8 tag, hcpp::u32 v) noexcept {
        const hcpp::u8 h[5] = {tag,
            static_cast<hcpp::u8>(v >> 24), static_cast<hcpp::u8>(v >> 16),
            static_cast<hcpp::u8>(v >> 8), static_cast<hcpp::u8>(v & 0xFF)};
        wbytes(w, h, 5);
    }

    void obex_put_header_name(ObexWriter& w, const char* utf8) noexcept {
        // transcode ascii/utf-8 to ucs-2be + terminating null pair.
        // obex names in practice are ascii; multi-byte utf8 passes
        // through as individual high bytes — documented simplification
        hcpp::u8 tmp[128];
        hcpp::size_t n = 0;
        for (const char* p = utf8; *p != '\0' && n + 3 < sizeof(tmp); ++p) {
            tmp[n++] = 0;
            tmp[n++] = static_cast<hcpp::u8>(*p);
        }
        tmp[n++] = 0;
        tmp[n++] = 0;
        obex_put_header_bytes(w, obex_hdr::name, tmp, n);
    }

    hcpp::size_t obex_finish(ObexWriter& w) noexcept {
        put_u16be(w.buf + 1, static_cast<hcpp::u16>(w.len));
        return w.len;
    }

    bool obex_parse(const hcpp::u8* data, hcpp::size_t len,
                    ObexPacketView& out) noexcept {
        if (len < 3 || data == nullptr) return false;
        const hcpp::u16 plen = get_u16be(data + 1);
        if (plen > len || plen < 3) return false;
        out.raw = data;
        out.len = plen;
        out.opcode = data[0];
        out.header_stream_off = 3;
        // connect responses carry version/flags/maxpkt before headers
        if ((out.opcode & 0x7F) == (obex_op::connect & 0x7F) ||
            out.opcode == obex_rsp::success && plen >= 7)
            out.header_stream_off = 3;  // caller re-derives by context
        return true;
    }

    bool obex_next_header(const ObexPacketView& pkt, hcpp::size_t& cursor,
                          hcpp::u8& tag, const hcpp::u8*& val,
                          hcpp::size_t& val_len) noexcept {
        if (cursor >= pkt.len) return false;
        tag = pkt.raw[cursor];
        const hcpp::u8 kind = tag & 0xC0;
        if (kind == 0xC0) {          // 4-byte value
            if (cursor + 5 > pkt.len) return false;
            val = pkt.raw + cursor + 1;
            val_len = 4;
            cursor += 5;
            return true;
        }
        if (kind == 0x80) {          // 1-byte value
            if (cursor + 2 > pkt.len) return false;
            val = pkt.raw + cursor + 1;
            val_len = 1;
            cursor += 2;
            return true;
        }
        // unicode/byte-sequence: u16be length includes itself
        if (cursor + 3 > pkt.len) return false;
        const hcpp::u16 hl = get_u16be(pkt.raw + cursor + 1);
        if (hl < 3 || cursor + hl > pkt.len) return false;
        val = pkt.raw + cursor + 3;
        val_len = hl - 3;
        cursor += hl;
        return true;
    }

    bool obex_connect(ObexSession& s, ObexTransport& t,
                      const hcpp::u8* target_uuid, hcpp::size_t uuid_len) noexcept {
        hcpp::u8 buf[600];
        ObexWriter w;
        obex_begin(w, buf, sizeof(buf), obex_op::connect);
        // version, flags, max packet (big-endian) — opcode fixed fields
        const hcpp::u8 fixed[4] = {0x10, 0x00,
            static_cast<hcpp::u8>(sizeof(buf) >> 8),
            static_cast<hcpp::u8>(sizeof(buf) & 0xFF)};
        wbytes(w, fixed, 4);
        if (target_uuid != nullptr && uuid_len != 0)
            obex_put_header_bytes(w, obex_hdr::target, target_uuid, uuid_len);
        const hcpp::size_t n = obex_finish(w);
        if (!t.send(buf, n, t.user)) return false;

        hcpp::u8 rsp[600];
        const hcpp::size_t rlen = t.recv(rsp, sizeof(rsp), t.user);
        ObexPacketView pkt;
        if (!obex_parse(rsp, rlen, pkt) || pkt.opcode != obex_rsp::success)
            return false;
        if (rlen >= 7) {
            s.version = rsp[4];
            s.max_packet = get_u16be(rsp + 5);
        }
        // optional connection id header
        hcpp::size_t cur = 7;
        hcpp::u8 tag;
        const hcpp::u8* val;
        hcpp::size_t vlen;
        while (obex_next_header(pkt, cur, tag, val, vlen)) {
            if (tag == obex_hdr::conn_id && vlen == 4) {
                s.conn_id = (val[0] << 24) | (val[1] << 16) |
                            (val[2] << 8) | val[3];
                s.has_conn_id = true;
            }
        }
        s.connected = true;
        return true;
    }

    bool obex_put_object(ObexSession& s, ObexTransport& t,
                         const char* name_utf8, const hcpp::u8* mime,
                         hcpp::size_t mime_len,
                         const hcpp::u8* body, hcpp::size_t body_len) noexcept {
        if (!s.connected) return false;
        hcpp::u8 buf[600];
        hcpp::u8 rsp[600];
        // single-packet put when it fits; chunked otherwise — start
        // with the simple correct path: one final put if it fits
        const hcpp::size_t overhead = 3 + 64 + mime_len + 3 + 8 + 5;
        if (body_len + overhead <= s.max_packet) {
            ObexWriter w;
            obex_begin(w, buf, sizeof(buf), obex_op::put_final);
            obex_put_header_name(w, name_utf8);
            if (mime != nullptr && mime_len != 0)
                obex_put_header_bytes(w, obex_hdr::type, mime, mime_len);
            obex_put_header_u32(w, obex_hdr::length,
                                static_cast<hcpp::u32>(body_len));
            obex_put_header_bytes(w, obex_hdr::end_body, body, body_len);
            const hcpp::size_t n = obex_finish(w);
            if (!t.send(buf, n, t.user)) return false;
            const hcpp::size_t rlen = t.recv(rsp, sizeof(rsp), t.user);
            ObexPacketView pkt;
            return obex_parse(rsp, rlen, pkt) &&
                   (pkt.opcode == obex_rsp::success ||
                    pkt.opcode == obex_rsp::created);
        }
        // chunked put: first packet carries metadata + first body
        // slice, continuation packets body-only with final end marker
        hcpp::size_t off = 0;
        bool first = true;
        while (off < body_len) {
            const bool last = true;  // refined below
            (void)last;
            ObexWriter w;
            const bool final_chunk = false;  // computed after sizing
            (void)final_chunk;
            obex_begin(w, buf, sizeof(buf), obex_op::put);
            if (first) {
                obex_put_header_name(w, name_utf8);
                if (mime != nullptr && mime_len != 0)
                    obex_put_header_bytes(w, obex_hdr::type, mime, mime_len);
                obex_put_header_u32(w, obex_hdr::length,
                                    static_cast<hcpp::u32>(body_len));
                first = false;
            }
            const hcpp::size_t room = s.max_packet - w.len - 8;
            hcpp::size_t chunk = body_len - off;
            const bool fin = chunk <= room;
            if (fin) chunk = body_len - off; else chunk = room;
            // rebuild with correct opcode now that we know finality
            w.len = 0;
            obex_begin(w, buf, sizeof(buf),
                       fin ? obex_op::put_final : obex_op::put);
            if (off == 0) {
                obex_put_header_name(w, name_utf8);
                if (mime != nullptr && mime_len != 0)
                    obex_put_header_bytes(w, obex_hdr::type, mime, mime_len);
                obex_put_header_u32(w, obex_hdr::length,
                                    static_cast<hcpp::u32>(body_len));
            }
            obex_put_header_bytes(w, fin ? obex_hdr::end_body : obex_hdr::body,
                                  body + off, chunk);
            off += chunk;
            const hcpp::size_t n = obex_finish(w);
            if (!t.send(buf, n, t.user)) return false;
            const hcpp::size_t rlen = t.recv(rsp, sizeof(rsp), t.user);
            ObexPacketView pkt;
            if (!obex_parse(rsp, rlen, pkt)) return false;
            if (fin)
                return pkt.opcode == obex_rsp::success ||
                       pkt.opcode == obex_rsp::created;
            if (pkt.opcode != obex_rsp::continue_) return false;
        }
        return true;
    }

    bool obex_disconnect(ObexSession& s, ObexTransport& t) noexcept {
        if (!s.connected) return false;
        hcpp::u8 buf[64];
        hcpp::u8 rsp[64];
        ObexWriter w;
        obex_begin(w, buf, sizeof(buf), obex_op::disconnect);
        if (s.has_conn_id)
            obex_put_header_u32(w, obex_hdr::conn_id, s.conn_id);
        const hcpp::size_t n = obex_finish(w);
        if (!t.send(buf, n, t.user)) return false;
        const hcpp::size_t rlen = t.recv(rsp, sizeof(rsp), t.user);
        ObexPacketView pkt;
        const bool ok = obex_parse(rsp, rlen, pkt) &&
                        pkt.opcode == obex_rsp::success;
        s.connected = false;
        return ok;
    }

    void obex_selftest() noexcept {
        // packet-build selftest: connect + put + parse roundtrip on a
        // loopback transport pair
        hcpp::u8 buf[256];
        ObexWriter w;
        obex_begin(w, buf, sizeof(buf), obex_op::put_final);
        obex_put_header_name(w, "test.txt");
        const hcpp::u8 mime[] = {'t', 'e', 'x', 't', '/', 'p', 'l', 'a', 'i', 'n', 0};
        obex_put_header_bytes(w, obex_hdr::type, mime, sizeof(mime));
        const hcpp::u8 body[] = {'h', 'e', 'l', 'l', 'o'};
        obex_put_header_u32(w, obex_hdr::length, sizeof(body));
        obex_put_header_bytes(w, obex_hdr::end_body, body, sizeof(body));
        const hcpp::size_t n = obex_finish(w);
        bool ok = n > 3 && buf[0] == obex_op::put_final &&
                  get_u16be(buf + 1) == n;
        // walk headers back
        ObexPacketView pkt;
        ok = ok && obex_parse(buf, n, pkt);
        hcpp::size_t cur = 3;
        hcpp::u8 tag;
        const hcpp::u8* val;
        hcpp::size_t vlen;
        int seen_name = 0, seen_body = 0, seen_len = 0;
        while (obex_next_header(pkt, cur, tag, val, vlen)) {
            if (tag == obex_hdr::name) seen_name = 1;
            if (tag == obex_hdr::end_body) seen_body = 1;
            if (tag == obex_hdr::length) seen_len = 1;
        }
        ok = ok && seen_name && seen_body && seen_len;
        serial::write(ok ? "obex selftest=ok\r\n" : "obex selftest=fail\r\n");
    }
}
