#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // OBEX (IrDA Object Exchange, adopted by Bluetooth): binary
    // session protocol — the "binary HTTP" of the Bluetooth world.
    // Runs over L2CAP/RFCOMM. Foundation for OPP (push), FTP, PBAP,
    // MAP, SyncML.
    //
    // Packet: opcode(1) length(2, big-endian, includes itself) then
    // opcode-specific fields and a header stream. Headers are TLV:
    // the tag's top 2 bits declare the encoding (unicode text /
    // byte sequence / 1-byte / 4-byte).
    namespace obex_op {
        constexpr hcpp::u8 connect    = 0x80;
        constexpr hcpp::u8 disconnect = 0x81;
        constexpr hcpp::u8 put        = 0x02;
        constexpr hcpp::u8 put_final  = 0x82;
        constexpr hcpp::u8 get        = 0x03;
        constexpr hcpp::u8 get_final  = 0x83;
        constexpr hcpp::u8 abort_op   = 0xFF;
        constexpr hcpp::u8 final_bit  = 0x80;
    }

    namespace obex_rsp {
        constexpr hcpp::u8 continue_  = 0x90;
        constexpr hcpp::u8 success    = 0xA0;
        constexpr hcpp::u8 created    = 0xA1;
        constexpr hcpp::u8 accepted   = 0xA2;
        constexpr hcpp::u8 bad_req    = 0xC0;
        constexpr hcpp::u8 forbidden  = 0xC3;
        constexpr hcpp::u8 not_found  = 0xC4;
    }

    namespace obex_hdr {
        constexpr hcpp::u8 name       = 0x01;  // unicode text
        constexpr hcpp::u8 type       = 0x42;  // byte sequence
        constexpr hcpp::u8 length     = 0xC3;  // 4-byte total obj len
        constexpr hcpp::u8 body       = 0x48;  // byte sequence chunk
        constexpr hcpp::u8 end_body   = 0x49;  // final body chunk
        constexpr hcpp::u8 target     = 0x46;  // byte sequence uuid
        constexpr hcpp::u8 who        = 0x4A;
        constexpr hcpp::u8 conn_id    = 0xCB;  // 4-byte
    }

    struct ObexSession {
        bool connected = false;
        hcpp::u8 version = 0x10;   // obex 1.0
        hcpp::u16 max_packet = 512;
        hcpp::u32 conn_id = 0;
        bool has_conn_id = false;
    };

    // Writer/reader over a static byte span, big-endian packet format.
    struct ObexWriter {
        hcpp::u8* buf;
        hcpp::size_t cap;
        hcpp::size_t len = 0;
    };

    void obex_begin(ObexWriter& w, hcpp::u8* buf, hcpp::size_t cap,
                    hcpp::u8 opcode) noexcept;
    void obex_put_header_bytes(ObexWriter& w, hcpp::u8 tag,
                               const hcpp::u8* data, hcpp::size_t n) noexcept;
    void obex_put_header_u32(ObexWriter& w, hcpp::u8 tag, hcpp::u32 v) noexcept;
    // unicode text header: utf-8 input transcoded to ucs-2be with
    // trailing null, as the spec requires
    void obex_put_header_name(ObexWriter& w, const char* utf8) noexcept;
    // backpatch the big-endian length field, return final size
    hcpp::size_t obex_finish(ObexWriter& w) noexcept;

    // parse a response packet: returns opcode, extracts length.
    // headers are walkable afterwards with obex_next_header.
    struct ObexPacketView {
        const hcpp::u8* raw;
        hcpp::size_t len;
        hcpp::u8 opcode = 0;
        hcpp::size_t header_stream_off = 3;
    };

    bool obex_parse(const hcpp::u8* data, hcpp::size_t len,
                    ObexPacketView& out) noexcept;
    // iterate headers: returns tag, fills value span; advances cursor
    bool obex_next_header(const ObexPacketView& pkt, hcpp::size_t& cursor,
                          hcpp::u8& tag, const hcpp::u8*& val,
                          hcpp::size_t& val_len) noexcept;

    // client helpers over an l2cap-like byte transport callback
    struct ObexTransport {
        // user-supplied: send bytes, receive into buf (return count)
        bool (*send)(const hcpp::u8* data, hcpp::size_t len, void* user);
        hcpp::size_t (*recv)(hcpp::u8* buf, hcpp::size_t cap, void* user);
        void* user = nullptr;
    };

    bool obex_connect(ObexSession& s, ObexTransport& t,
                      const hcpp::u8* target_uuid, hcpp::size_t uuid_len) noexcept;
    bool obex_put_object(ObexSession& s, ObexTransport& t,
                         const char* name_utf8, const hcpp::u8* mime,
                         hcpp::size_t mime_len,
                         const hcpp::u8* body, hcpp::size_t body_len) noexcept;
    bool obex_disconnect(ObexSession& s, ObexTransport& t) noexcept;

    void obex_selftest() noexcept;
}
