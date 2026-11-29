#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // gatt/att core — see gatt.cc for scope notes
    struct AttPdu {
        hcpp::u8 opcode = 0;
        const hcpp::u8* params = nullptr;
        hcpp::size_t len = 0;
        hcpp::u16 error_handle = 0;
        hcpp::u8 error_code = 0;
        bool valid = false;
    };
    hcpp::size_t att_build_read_by_type(hcpp::u8* out, hcpp::size_t cap,
                                        hcpp::u16 start, hcpp::u16 end,
                                        hcpp::u16 uuid) noexcept;
    hcpp::size_t att_build_read(hcpp::u8* out, hcpp::size_t cap,
                                hcpp::u16 handle) noexcept;
    hcpp::size_t att_build_write(hcpp::u8* out, hcpp::size_t cap,
                                 hcpp::u16 handle, const hcpp::u8* value,
                                 hcpp::size_t vlen) noexcept;
    bool att_parse(const hcpp::u8* data, hcpp::size_t len,
                   AttPdu& out) noexcept;
    bool gatt_selftest() noexcept;
}
