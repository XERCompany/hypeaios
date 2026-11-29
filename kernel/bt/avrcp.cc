#include "avrcp.h"
#include "kernel/serial.hpp"

namespace hype::bt {

    namespace {
        constexpr hcpp::u8 ctype_control = 0x0;
        constexpr hcpp::u8 ctype_accepted = 0x9;
        constexpr hcpp::u8 opcode_passthrough = 0x7C;
        constexpr hcpp::u8 opcode_vendor_dep = 0x00;
        constexpr hcpp::u8 subunit_panel = 0x09;

        hcpp::size_t frame_head(hcpp::u8 ctype, hcpp::u8 opcode,
                                hcpp::u8* out) noexcept {
            out[0] = static_cast<hcpp::u8>((ctype << 4) | subunit_panel);
            out[1] = opcode;
            out[2] = 0;  // subunit byte 2: page + extension, 0 common
            return 3;
        }
    }

    hcpp::size_t avrcp_build_passthrough(hcpp::u8 op, bool release,
                                         hcpp::u8* out, hcpp::size_t cap) noexcept {
        if (cap < 5) return 0;
        hcpp::size_t n = frame_head(ctype_control, opcode_passthrough, out);
        out[n++] = static_cast<hcpp::u8>(op | (release ? 0x80 : 0x00));
        out[n++] = 0;  // operation data field length 0 for these ops
        return n;
    }

    hcpp::size_t avrcp_build_pdu(hcpp::u8 pdu_id, const hcpp::u8* params,
                                 hcpp::size_t params_len,
                                 hcpp::u8* out, hcpp::size_t cap) noexcept {
        if (cap < 9 + params_len) return 0;
        hcpp::size_t n = frame_head(ctype_control, opcode_vendor_dep, out);
        // company id: bluetooth sig 0x001958 packed in 3 bytes
        out[n++] = 0x00;
        out[n++] = 0x19;
        out[n++] = 0x58;
        out[n++] = pdu_id;
        out[n++] = 0;  // reserved/packet type single
        out[n++] = static_cast<hcpp::u8>((params_len >> 8) & 0xFF);
        out[n++] = static_cast<hcpp::u8>(params_len & 0xFF);
        for (hcpp::size_t i = 0; i < params_len; ++i) out[n++] = params[i];
        return n;
    }

    hcpp::size_t avrcp_build_get_element_attributes(hcpp::u8* out,
                                                    hcpp::size_t cap) noexcept {
        // params: identifier(8 = 0 playing) + count(1) + attr ids(4 each)
        hcpp::u8 params[8 + 1 + 4 * 4];
        for (int i = 0; i < 8; ++i) params[i] = 0;
        params[8] = 4;
        const hcpp::u32 attrs[4] = {
            avrcp_attr::title, avrcp_attr::artist,
            avrcp_attr::album, avrcp_attr::duration
        };
        for (int a = 0; a < 4; ++a) {
            params[9 + a * 4] = static_cast<hcpp::u8>(attrs[a] >> 24);
            params[10 + a * 4] = static_cast<hcpp::u8>(attrs[a] >> 16);
            params[11 + a * 4] = static_cast<hcpp::u8>(attrs[a] >> 8);
            params[12 + a * 4] = static_cast<hcpp::u8>(attrs[a] & 0xFF);
        }
        return avrcp_build_pdu(avrcp_pdu::get_element_attributes,
                               params, sizeof(params), out, cap);
    }

    bool avrcp_parse(const hcpp::u8* data, hcpp::size_t len,
                     AvrcpFrame& out) noexcept {
        if (len < 3 || data == nullptr) return false;
        out.ctype = static_cast<hcpp::u8>((data[0] >> 4) & 0xF);
        out.opcode = data[1];
        const hcpp::size_t oplen = len - 3;
        const hcpp::size_t copy = oplen < sizeof(out.operands) ?
            oplen : sizeof(out.operands);
        for (hcpp::size_t i = 0; i < copy; ++i) out.operands[i] = data[3 + i];
        out.operands_len = copy;
        return true;
    }

    hcpp::size_t avrcp_target_handle(const hcpp::u8* data, hcpp::size_t len,
                                     hcpp::u8* rsp, hcpp::size_t cap,
                                     bool* is_passthrough, hcpp::u8* op_out) noexcept {
        AvrcpFrame f;
        if (!avrcp_parse(data, len, f) || cap < 4) return 0;
        if (f.opcode == opcode_passthrough && f.operands_len >= 1) {
            if (is_passthrough != nullptr) *is_passthrough = true;
            if (op_out != nullptr)
                *op_out = static_cast<hcpp::u8>(f.operands[0] & 0x7F);
            // accepted response echoes the operands
            hcpp::size_t n = frame_head(ctype_accepted, opcode_passthrough, rsp);
            for (hcpp::size_t i = 0; i < f.operands_len && n < cap; ++i)
                rsp[n++] = f.operands[i];
            return n;
        }
        if (is_passthrough != nullptr) *is_passthrough = false;
        return 0;
    }

    void avrcp_selftest() noexcept {
        // build press+release play, loop through the target handler,
        // validate accepted echo and parsed op
        hcpp::u8 cmd[16];
        const hcpp::size_t n = avrcp_build_passthrough(avrcp_op::play,
                                                       false, cmd, sizeof(cmd));
        hcpp::u8 rsp[16];
        bool is_pt = false;
        hcpp::u8 op = 0;
        const hcpp::size_t rn = avrcp_target_handle(cmd, n, rsp, sizeof(rsp),
                                                    &is_pt, &op);
        bool ok = n >= 4 && rn >= 4 && is_pt && op == avrcp_op::play &&
                  (rsp[0] >> 4) == ctype_accepted;
        // metadata request structure sanity
        hcpp::u8 meta[64];
        const hcpp::size_t mn = avrcp_build_get_element_attributes(meta,
                                                                   sizeof(meta));
        ok = ok && mn > 9 && meta[6] == avrcp_pdu::get_element_attributes;
        serial::write(ok ? "avrcp selftest=ok\r\n" : "avrcp selftest=fail\r\n");
    }
}
