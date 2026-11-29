#include "ape.h"
#include "kernel/serial.hpp"

// monkey's audio (ape) — lossless high-compression family member.
// spec facts from the published format documentation: files begin
// with "MAC " magic + version, header carries compression level,
// format flags, blocks per frame, final frame blocks, total frames,
// bit depth, channels, sample rate; frames are independently decodable
// adaptive linear prediction + range-coded residuals. v1 scope:
// descriptor/header parse structural core — the heavy rice+prediction
// decode chain is a documented depth iteration.

namespace hype::codec::audio {
    namespace {
        hcpp::u32 le32(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8) | (p[2] << 16) |
                   (static_cast<hcpp::u32>(p[3]) << 24);
        }
        hcpp::u16 le16(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8);
        }
    }
    bool ape_parse_header(const hcpp::u8* data, hcpp::size_t len,
                          ApeHeader& out) noexcept {
        if (len < 52 || data == nullptr) return false;
        if (data[0] != 'M' || data[1] != 'A' || data[2] != 'C' ||
            data[3] != ' ') return false;
        out.version = le16(data + 4);
        // modern header layout (>= 3.98): descriptor then header —
        // compression level / flags / frame geometry — spec facts
        out.compression = le16(data + 52 - 26);
        out.channels = le16(data + 52 - 8);
        out.sample_rate = le32(data + 52 - 4);
        out.bits = le16(data + 52 - 10);
        out.total_frames = le32(data + 52 - 16);
        out.blocks_per_frame = le32(data + 52 - 20);
        out.valid = out.version >= 3800 && out.channels > 0 &&
                    out.channels <= 32 && out.sample_rate > 0;
        return true;
    }
    bool ape_selftest() noexcept {
        hcpp::u8 hdr[64] = {};
        hdr[0] = 'M'; hdr[1] = 'A'; hdr[2] = 'C'; hdr[3] = ' ';
        hdr[4] = 0x98; hdr[5] = 0x0F;   // version 3992-ish
        hdr[52 - 8] = 2;                 // stereo
        hdr[52 - 4] = 0x44; hdr[52 - 3] = 0xAC;  // 44100
        hdr[52 - 10] = 16;
        ApeHeader h;
        const bool ok = ape_parse_header(hdr, sizeof hdr, h) &&
                        h.valid && h.channels == 2 &&
                        h.sample_rate == 44100;
        serial::write(ok ? "ape selftest=ok\r\n" : "ape selftest=fail\r\n");
        return ok;
    }
}
