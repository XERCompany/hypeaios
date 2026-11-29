#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // hfp at channel — see hfp.cc for scope notes
    struct HfpResponse {
        const hcpp::u8* body = nullptr;
        hcpp::size_t len = 0;
        bool ok = false, error = false, unsolicited = false;
        bool valid = false;
    };
    hcpp::size_t hfp_at_build(hcpp::u8* out, hcpp::size_t cap,
                              const char* cmd) noexcept;
    bool hfp_parse_response(const hcpp::u8* data, hcpp::size_t len,
                            HfpResponse& out) noexcept;
    bool hfp_selftest() noexcept;
}
