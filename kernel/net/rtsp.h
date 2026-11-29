#pragma once
#include "hcpp/types.hpp"
namespace hype::net {
    // rtsp client core (rfc 2326): options/describe/setup/play/
    // teardown request building and response parsing, sdp media
    // extraction. interleaved rtp-over-tcp v1 transport.
    struct RtspSession {
        hcpp::u16 cseq = 1;
        char session_id[64];
        char control_url[192];
        bool has_session = false;
    };
    // build a request line + headers; returns length
    hcpp::size_t rtsp_build_request(RtspSession& s, const char* method,
                                    const char* url, const char* extra_headers,
                                    char* out, hcpp::size_t cap) noexcept;
    // parse a response: status code, session header capture
    bool rtsp_parse_response(const char* data, hcpp::size_t len,
                             int& status_out, RtspSession& s) noexcept;
    // sdp media extraction: first audio/video control url + rtpmap
    struct SdpMedia {
        char control[160];
        char rtpmap[96];
        hcpp::u8 payload_type = 0;
        bool is_audio = false;
        bool valid = false;
    };
    bool rtsp_parse_sdp(const char* sdp, hcpp::size_t len, SdpMedia& out) noexcept;
    bool rtsp_selftest() noexcept;
}
