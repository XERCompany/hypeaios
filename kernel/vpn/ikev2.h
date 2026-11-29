#pragma once
#include "hcpp/types.hpp"
namespace hype::vpn {
    // ikev2 (rfc 7296) client structural layer — see ikev2.cc notes
    struct IkeHeader {
        hcpp::u64 spi_i = 0;
        hcpp::u64 spi_r = 0;
        hcpp::u8 next_payload = 0;
        hcpp::u8 exchange = 0;
        hcpp::u8 flags = 0;
        hcpp::u32 msgid = 0;
        hcpp::u32 length = 0;
        bool valid = false;
    };
    hcpp::size_t ike_build_header(hcpp::u8* out, hcpp::size_t cap,
                                  const IkeHeader& h) noexcept;
    hcpp::size_t ike_append_payload(hcpp::u8* out, hcpp::size_t cap,
                                    hcpp::size_t pos,
                                    hcpp::u8 next_payload, bool critical,
                                    const hcpp::u8* data, hcpp::size_t len) noexcept;
    bool ike_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          IkeHeader& out) noexcept;
    bool ike_selftest() noexcept;
}
