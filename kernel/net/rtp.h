#pragma once
#include "hcpp/types.hpp"
namespace hype::net {
    struct RtpPacket {
        hcpp::u8 payload_type = 0;
        bool marker = false;
        hcpp::u16 sequence = 0;
        hcpp::u32 timestamp = 0;
        hcpp::u32 ssrc = 0;
        const hcpp::u8* payload = nullptr;
        hcpp::size_t payload_len = 0;
        bool valid = false;
    };
    hcpp::size_t rtp_build(hcpp::u8* out, hcpp::size_t cap,
                           hcpp::u8 payload_type, hcpp::u16 seq,
                           hcpp::u32 timestamp, hcpp::u32 ssrc,
                           const hcpp::u8* payload, hcpp::size_t plen,
                           bool marker) noexcept;
    bool rtp_parse(const hcpp::u8* data, hcpp::size_t len,
                   RtpPacket& out) noexcept;
    hcpp::u8 rtp_pcmu_encode(hcpp::i16 sample) noexcept;
    hcpp::i16 rtp_pcmu_decode(hcpp::u8 u) noexcept;
    bool rtp_selftest() noexcept;
}
