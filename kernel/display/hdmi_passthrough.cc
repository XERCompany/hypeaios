#include "hdmi_passthrough.h"
#include "kernel/serial.hpp"

// hdmi bitstream passthrough — compressed audio (truehd/dts-hd/ac3)
// over hdmi per cea-861 spec facts: compressed formats use audio
// coding type fields in the infoframe + iec 61937 encapsulation —
// compressed frames wrapped in burst-preamble (pa/pb sync words
// 0xF872/0x4E1F, pc data-type field, pd payload) padded to the
// iec958 frame rate. v1 scope: burst preamble construction for the
// passthrough path.

namespace hype::display {
    hcpp::size_t hdmi_61937_burst(hcpp::u8* out, hcpp::size_t cap,
                                  hcpp::u8 data_type,
                                  const hcpp::u8* frame,
                                  hcpp::size_t frame_len) noexcept {
        // burst preamble: pa pb pc pd then payload — spec facts,
        // 16-bit big-endian fields
        if (cap < 8 + frame_len) return 0;
        out[0] = 0xF8; out[1] = 0x72;   // pa
        out[2] = 0x4E; out[3] = 0x1F;   // pb
        out[4] = 0; out[5] = data_type; // pc: data type low bits
        const hcpp::u16 pd = static_cast<hcpp::u16>(frame_len * 8);
        out[6] = static_cast<hcpp::u8>(pd >> 8);  // pd in bits
        out[7] = static_cast<hcpp::u8>(pd);
        for (hcpp::size_t i = 0; i < frame_len; ++i)
            out[8 + i] = frame[i];
        return 8 + frame_len;
    }
    bool hdmi_passthrough_selftest() noexcept {
        hcpp::u8 buf[64];
        const hcpp::u8 payload[4] = {1, 2, 3, 4};
        const hcpp::size_t n = hdmi_61937_burst(buf, sizeof buf, 0x15,
                                                payload, 4);
        bool ok = n == 12 && buf[0] == 0xF8 && buf[1] == 0x72 &&
                  buf[2] == 0x4E && buf[3] == 0x1F;
        // pd counts bits — spec fact
        ok = ok && (buf[6] << 8 | buf[7]) == 32;
        serial::write(ok ? "hdmi-pt selftest=ok\r\n" :
                           "hdmi-pt selftest=fail\r\n");
        return ok;
    }
}
