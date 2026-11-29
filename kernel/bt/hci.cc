#include "kernel/bt/hci.h"

namespace hype::bt::hci {
    hcpp::size_t build_command(hcpp::u8* out, hcpp::size_t cap,
                               hcpp::u16 opcode,
                               const hcpp::u8* params,
                               hcpp::u8 param_len) noexcept {
        if (cap < 4u + param_len) return 0;
        out[0] = 0x01;  // HCI command packet
        out[1] = static_cast<hcpp::u8>(opcode & 0xFF);
        out[2] = static_cast<hcpp::u8>((opcode >> 8) & 0xFF);
        out[3] = param_len;
        for (hcpp::u8 i = 0; i < param_len; ++i) out[4 + i] = params[i];
        return 4u + param_len;
    }

    bool parse_event(const hcpp::u8* data, hcpp::size_t len,
                     Event& out) noexcept {
        if (len < 2) return false;
        out.code = data[0];
        out.param_len = data[1];
        if (len < 2u + out.param_len) return false;
        out.params = data + 2;
        return true;
    }
}
