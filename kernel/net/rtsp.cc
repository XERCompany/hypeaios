#include "rtsp.h"
#include "kernel/serial.hpp"
namespace hype::net {
    namespace {
        hcpp::size_t slen(const char* s) noexcept {
            hcpp::size_t n = 0;
            while (s[n] != '\0') ++n;
            return n;
        }
        void scopy(char* dst, hcpp::size_t cap, const char* src, hcpp::size_t n) noexcept {
            hcpp::size_t i = 0;
            for (; i < n && i + 1 < cap; ++i) dst[i] = src[i];
            dst[i] = '\0';
        }
    }
    hcpp::size_t rtsp_build_request(RtspSession& s, const char* method,
                                    const char* url, const char* extra,
                                    char* out, hcpp::size_t cap) noexcept {
        hcpp::size_t n = 0;
        auto put = [&](const char* str) {
            for (hcpp::size_t i = 0; str[i] != '\0' && n < cap; ++i) out[n++] = str[i];
        };
        put(method);
        put(" ");
        put(url);
        put(" RTSP/1.0\r\nCSeq: ");
        char num[8];
        int v = s.cseq++;
        int nd = 0;
        char tmp[8];
        while (v > 0 && nd < 6) { tmp[nd++] = static_cast<char>('0' + v % 10); v /= 10; }
        for (int i = nd - 1; i >= 0; --i) num[nd - 1 - i] = tmp[i];
        num[nd] = '\0';
        put(num);
        put("\r\n");
        if (s.has_session) {
            put("Session: ");
            put(s.session_id);
            put("\r\n");
        }
        if (extra != nullptr) put(extra);
        put("\r\n");
        return n;
    }
    bool rtsp_parse_response(const char* data, hcpp::size_t len,
                             int& status_out, RtspSession& s) noexcept {
        if (len < 12 || data[0] != 'R') return false;
        status_out = (data[9] - '0') * 100 + (data[10] - '0') * 10 + (data[11] - '0');
        // scan headers for Session:
        for (hcpp::size_t i = 0; i + 8 < len; ++i) {
            if (data[i] == 'S' && data[i + 1] == 'e' && data[i + 2] == 's') {
                hcpp::size_t start = i + 9;
                while (start < len && data[start] == ' ') ++start;
                hcpp::size_t end = start;
                while (end < len && data[end] != '\r' && data[end] != ';') ++end;
                scopy(s.session_id, sizeof(s.session_id), data + start, end - start);
                s.has_session = true;
                return true;
            }
        }
        return true;
    }
    bool rtsp_parse_sdp(const char* sdp, hcpp::size_t len, SdpMedia& out) noexcept {
        bool in_audio = false;
        hcpp::size_t pos = 0;
        while (pos < len) {
            hcpp::size_t eol = pos;
            while (eol < len && sdp[eol] != '\n') ++eol;
            if (pos + 9 < len && sdp[pos] == 'm' && sdp[pos + 1] == '=') {
                in_audio = sdp[pos + 2] == 'a';
                // payload type digits after "RTP/AVP "
                for (hcpp::size_t i = pos; i + 3 < eol; ++i)
                    if (sdp[i] == 'P' && sdp[i + 1] == ' ') {
                        hcpp::u32 pt = 0;
                        hcpp::size_t d = i + 2;
                        while (d < eol && sdp[d] >= '0' && sdp[d] <= '9') {
                            pt = pt * 10 + static_cast<hcpp::u32>(sdp[d] - '0');
                            ++d;
                        }
                        out.payload_type = static_cast<hcpp::u8>(pt);
                        break;
                    }
            } else if (in_audio && pos + 7 < len && sdp[pos] == 'a' && sdp[pos + 1] == '=') {
                if (sdp[pos + 2] == 'c')  // a=control:
                    scopy(out.control, sizeof(out.control), sdp + pos + 10, eol - pos - 10);
                else if (sdp[pos + 2] == 'r')  // a=rtpmap:
                    scopy(out.rtpmap, sizeof(out.rtpmap), sdp + pos + 9, eol - pos - 9);
            }
            pos = eol + 1;
        }
        out.is_audio = in_audio;
        out.valid = in_audio && out.control[0] != '\0';
        return out.valid;
    }
    bool rtsp_selftest() noexcept {
        RtspSession s;
        char req[512];
        const hcpp::size_t n = rtsp_build_request(s, "DESCRIBE",
            "rtsp://cam.local/stream1", nullptr, req, sizeof(req));
        bool ok = n > 20 && req[0] == 'D' && s.cseq == 2;
        const char* rsp = "RTSP/1.0 200 OK\r\nCSeq: 1\r\nSession: abc123;timeout=60\r\n\r\n";
        int status = 0;
        ok = ok && rtsp_parse_response(rsp, 60, status, s) && status == 200 &&
             s.has_session && s.session_id[0] == 'a';
        const char* sdp = "v=0\r\nm=audio 0 RTP/AVP 96\r\na=rtpmap:96 mpeg4-generic/44100/2\r\na=control:trackID=1\r\n";
        SdpMedia m;
        ok = ok && rtsp_parse_sdp(sdp, 100, m) && m.valid && m.payload_type == 96;
        serial::write(ok ? "rtsp selftest=ok\r\n" : "rtsp selftest=fail\r\n");
        return ok;
    }
}
