#include "kernel/bt/l2cap.h"

namespace hype::bt::l2cap {
    namespace {
        inline void put16le(hcpp::u8* p, hcpp::u16 v) noexcept {
            p[0] = static_cast<hcpp::u8>(v & 0xFF);
            p[1] = static_cast<hcpp::u8>((v >> 8) & 0xFF);
        }
        inline hcpp::u16 get16le(const hcpp::u8* p) noexcept {
            return static_cast<hcpp::u16>(p[0] | (p[1] << 8));
        }
    }

    hcpp::size_t build_frame(hcpp::u8* out, hcpp::size_t cap,
                             hcpp::u16 cid,
                             const hcpp::u8* payload,
                             hcpp::size_t len) noexcept {
        if (cap < 4 + len || len > 0xFFFF) return 0;
        put16le(out, static_cast<hcpp::u16>(len));
        put16le(out + 2, cid);
        for (hcpp::size_t i = 0; i < len; ++i) out[4 + i] = payload[i];
        return 4 + len;
    }

    hcpp::size_t build_conn_request(hcpp::u8* out, hcpp::size_t cap,
                                    hcpp::u16 psm, hcpp::u16 src_cid,
                                    hcpp::u8 ident) noexcept {
        // signaling command inside a frame on CID 1
        hcpp::u8 sig[8];
        sig[0] = sig_conn_req;
        sig[1] = ident;
        put16le(sig + 2, 4);  // data length
        put16le(sig + 4, psm);
        put16le(sig + 6, src_cid);
        return build_frame(out, cap, cid_signaling, sig, sizeof(sig));
    }

    bool parse_frame(const hcpp::u8* data, hcpp::size_t len,
                     Parsed& out) noexcept {
        if (len < 4) return false;
        const hcpp::u16 plen = get16le(data);
        out.cid = get16le(data + 2);
        if (len < 4u + plen) return false;
        out.payload = data + 4;
        out.len = plen;
        return true;
    }
}
