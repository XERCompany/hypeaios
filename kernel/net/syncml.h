#pragma once
#include "hcpp/types.hpp"
namespace hype::net {
    // syncml structural core — see syncml.cc for scope notes
    struct SyncmlStatus {
        hcpp::u16 code = 0;
        bool valid = false;
    };
    hcpp::size_t syncml_build_add(hcpp::u8* out, hcpp::size_t cap,
                                  hcpp::u8 msg_id, hcpp::u16 cmd_id,
                                  const char* target_uri,
                                  const hcpp::u8* data,
                                  hcpp::size_t dlen) noexcept;
    bool syncml_parse_status(const hcpp::u8* xml, hcpp::size_t len,
                             SyncmlStatus& out) noexcept;
    bool syncml_selftest() noexcept;
}
