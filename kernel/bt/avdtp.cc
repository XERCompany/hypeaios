#include "kernel/bt/avdtp.h"

namespace hype::bt::avdtp {
    hcpp::size_t build_command(hcpp::u8* out, hcpp::size_t cap,
                               hcpp::u8 label, hcpp::u8 signal,
                               const hcpp::u8* params,
                               hcpp::size_t param_len) noexcept {
        if (cap < 2 + param_len) return 0;
        // single packet: label(4) | packet_type=single(2) | msg_type(2)
        out[0] = static_cast<hcpp::u8>((label << 4) | msg_command);
        out[1] = signal;
        for (hcpp::size_t i = 0; i < param_len; ++i) out[2 + i] = params[i];
        return 2 + param_len;
    }

    bool parse(const hcpp::u8* data, hcpp::size_t len,
               Parsed& out) noexcept {
        if (len < 2) return false;
        out.label = static_cast<hcpp::u8>(data[0] >> 4);
        out.msg_type = static_cast<hcpp::u8>(data[0] & 0x3);
        out.signal = data[1];
        out.params = data + 2;
        out.param_len = len - 2;
        return true;
    }

    void build_sbc_capability(hcpp::u8* out) noexcept {
        // capability LOSC=4: service-category codec + 4 octet SBC data
        out[0] = cap_media_codec;
        out[1] = 6;   // length: media-type/type + 4 sbc octets
        out[2] = 0x00;  // media type audio
        out[3] = codec_sbc;
        // SBC octet 1: freq 44.1(bit 6)+ch mode joint stereo(bit 1)
        out[4] = static_cast<hcpp::u8>((1 << 6) | (1 << 1));
        // octet 2: blocks 16(bit 4)|subbands 8(bit 2)|alloc loudness(bit0)
        out[5] = static_cast<hcpp::u8>((1 << 4) | (1 << 2) | 1);
        out[6] = 2;    // min bitpool
        out[7] = 53;   // max bitpool
    }
}
