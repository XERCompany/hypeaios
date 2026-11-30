#include "kernel/bt/btsession.h"

#include "kernel/bt/a2dp.h"
#include "kernel/bt/avdtp.h"
#include "kernel/serial.hpp"

namespace hype::bt::btsession {
    namespace {
        struct Session {
            SessionPhase phase = SessionPhase::idle;
            hcpp::u16 control_cid = 0;
            hcpp::u16 media_cid = 0;
            hcpp::u32 signals = 0;
            hcpp::u32 media = 0;
            // pending avdtp responses (accept frames), small fifo
            hcpp::u8 rspq[8][32];
            hcpp::size_t rsplen[8] = {};
            hcpp::u8 rsp_head = 0;
            hcpp::u8 rsp_tail = 0;
        };

        Session g_s;

        void queue_rsp(const hcpp::u8* data, hcpp::size_t len) noexcept {
            Session& s = g_s;
            const hcpp::u8 next = static_cast<hcpp::u8>((s.rsp_tail + 1) & 7);
            if (next == s.rsp_head) return;  // full — drop oldest risk
            if (len > sizeof(s.rspq[0])) len = sizeof(s.rspq[0]);
            for (hcpp::size_t i = 0; i < len; ++i) s.rspq[s.rsp_tail][i] = data[i];
            s.rsplen[s.rsp_tail] = len;
            s.rsp_tail = next;
        }

        // extract the negotiated sbc capability from a set-configuration
        // command payload: acp seid(1) then service capabilities as
        // [type,len,value...] — we want the media codec capability.
        bool extract_sbc_cap(const hcpp::u8* params, hcpp::size_t len,
                             hcpp::u8 cap_out[4]) noexcept {
            if (len < 2) return false;
            hcpp::size_t pos = 1;  // skip acp seid
            while (pos + 2 <= len) {
                const hcpp::u8 type = params[pos];
                const hcpp::u8 clen = params[pos + 1];
                if (pos + 2 + clen > len) return false;
                if (type == avdtp::cap_media_codec && clen >= 6 &&
                    params[pos + 2] >> 4 == 0 &&      // media type audio
                    params[pos + 3] == avdtp::codec_sbc) {
                    // sbc capability is the 4 bytes after media type/codec
                    for (int i = 0; i < 4; ++i)
                        cap_out[i] = params[pos + 4 + i];
                    return true;
                }
                pos += 2 + clen;
            }
            return false;
        }

        void handle_signal(const hcpp::u8* data, hcpp::size_t len) noexcept {
            avdtp::Parsed p;
            Session& s = g_s;
            if (!avdtp::parse(data, len, p)) return;
            if (p.msg_type != avdtp::msg_command) return;
            ++s.signals;
            hcpp::u8 rsp[24];
            // accept echo: label/msg_accept/signal + no params for most
            rsp[0] = static_cast<hcpp::u8>((p.label << 2) |
                                           (avdtp::msg_accept << 4) >> 2);
            // note: avdtp header packs label in bits 7-4 hmm — build via
            // the same layout parse expects: byte0 = label<<4 hmm — keep
            // it simple: mirror the command's first byte with type bits
            // replaced
            rsp[0] = static_cast<hcpp::u8>((data[0] & 0xF0) |
                                           (avdtp::msg_accept << 2));
            rsp[1] = p.signal;
            bool accept = true;
            switch (p.signal) {
                case avdtp::sig_discover:
                    s.phase = SessionPhase::discovered;
                    break;
                case avdtp::sig_set_configuration: {
                    hcpp::u8 cap[4];
                    if (extract_sbc_cap(p.params, p.param_len, cap) &&
                        a2dp::a2dp_configure(cap)) {
                        s.phase = SessionPhase::configured;
                    } else {
                        accept = false;
                    }
                    break;
                }
                case avdtp::sig_open:
                    if (s.phase == SessionPhase::configured)
                        s.phase = SessionPhase::open;
                    else
                        accept = false;
                    break;
                case avdtp::sig_start:
                    if (a2dp::a2dp_start())
                        s.phase = SessionPhase::streaming;
                    else
                        accept = false;
                    break;
                case avdtp::sig_suspend:
                case avdtp::sig_close:
                    a2dp::a2dp_stop();
                    s.phase = SessionPhase::configured;
                    break;
                default:
                    break;
            }
            if (!accept)
                rsp[0] = static_cast<hcpp::u8>((data[0] & 0xF0) |
                                               (avdtp::msg_reject << 2));
            queue_rsp(rsp, 2);
        }
    }

    void btsession_init() noexcept {
        g_s = Session{};
        a2dp::a2dp_init();
    }

    void btsession_bind(hcpp::u16 control_cid, hcpp::u16 media_cid) noexcept {
        g_s.control_cid = control_cid;
        g_s.media_cid = media_cid;
    }

    void btsession_acl_rx(hcpp::u16 cid, const hcpp::u8* data,
                          hcpp::size_t len) noexcept {
        if (cid == g_s.control_cid) {
            handle_signal(data, len);
        } else if (cid == g_s.media_cid) {
            ++g_s.media;
            a2dp::a2dp_media_receive(data, len);
        }
    }

    hcpp::size_t btsession_next_response(hcpp::u8* out,
                                         hcpp::size_t cap) noexcept {
        Session& s = g_s;
        if (s.rsp_head == s.rsp_tail) return 0;
        const hcpp::size_t len = s.rsplen[s.rsp_head] < cap
            ? s.rsplen[s.rsp_head] : cap;
        for (hcpp::size_t i = 0; i < len; ++i) out[i] = s.rspq[s.rsp_head][i];
        s.rsp_head = static_cast<hcpp::u8>((s.rsp_head + 1) & 7);
        return len;
    }

    SessionInfo btsession_info() noexcept {
        SessionInfo out{};
        out.phase = g_s.phase;
        out.control_cid = g_s.control_cid;
        out.media_cid = g_s.media_cid;
        out.signals_handled = g_s.signals;
        out.media_packets = g_s.media;
        return out;
    }

    bool btsession_selftest() noexcept {
        btsession_init();
        btsession_bind(0x40, 0x41);
        // drive the signaling chain: discover -> set-config -> open ->
        // start, then one media packet, then suspend.
        hcpp::u8 cmd[24];
        // discover: label 1 in high nibble per avdtp parse layout
        cmd[0] = static_cast<hcpp::u8>((1 << 4) | (avdtp::msg_command << 2));
        cmd[1] = avdtp::sig_discover;
        btsession_acl_rx(0x40, cmd, 2);
        bool ok = g_s.phase == SessionPhase::discovered;
        // set-configuration with sbc capability:
        // params: acp seid(1) + cap header + 6 codec bytes
        cmd[2] = 1;                    // acp seid
        cmd[3] = avdtp::cap_media_codec;
        cmd[4] = 6;                    // cap len
        cmd[5] = 0x00;                 // media type audio
        cmd[6] = avdtp::codec_sbc;
        cmd[7] = 0x29;                 // 44.1k joint stereo
        cmd[8] = 0xF4;                 // 16 blocks, 8 subbands
        cmd[9] = 2;                    // min bitpool
        cmd[10] = 53;                  // max bitpool
        cmd[1] = avdtp::sig_set_configuration;
        btsession_acl_rx(0x40, cmd, 11);
        ok = ok && g_s.phase == SessionPhase::configured;
        cmd[1] = avdtp::sig_open;
        btsession_acl_rx(0x40, cmd, 2);
        ok = ok && g_s.phase == SessionPhase::open;
        cmd[1] = avdtp::sig_start;
        btsession_acl_rx(0x40, cmd, 2);
        ok = ok && g_s.phase == SessionPhase::streaming;
        ok = ok && a2dp::a2dp_info().state == a2dp::SinkState::streaming;
        // responses queued for each accepted command
        hcpp::u8 rsp[32];
        hcpp::u32 responses = 0;
        while (btsession_next_response(rsp, sizeof(rsp)) != 0) ++responses;
        ok = ok && responses == 4;
        cmd[1] = avdtp::sig_suspend;
        btsession_acl_rx(0x40, cmd, 2);
        ok = ok && g_s.phase == SessionPhase::configured;
        serial::write(ok ? "btsession selftest=ok\r\n"
                         : "btsession selftest=fail\r\n");
        btsession_init();
        return ok;
    }
}
