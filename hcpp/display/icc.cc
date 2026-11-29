#include "icc.hpp"
#include "kernel/serial.hpp"

// icc profile parser — color management per the wave-2 color plan.
// spec facts from the published icc specification: 128-byte header
// (size, cmm, version, device class, data color space, pcs, magic
// 'acsp' at offset 36), then tag count + tag table (signature,
// offset, size). consumers: display color management — convert
// monitor rgb to pcs xyz/lab through the profile's matrix tags.

namespace hcpp::display {
    namespace {
        u32 be32(const u8* p) noexcept {
            return (static_cast<u32>(p[0]) << 24) | (p[1] << 16) |
                   (p[2] << 8) | p[3];
        }
    }
    bool icc_parse(const u8* data, size_t len, IccProfile& out) noexcept {
        if (len < 132 || data == nullptr) return false;
        // 'acsp' magic at offset 36 — spec fact
        if (data[36] != 'a' || data[37] != 'c' || data[38] != 's' ||
            data[39] != 'p') return false;
        out.size = be32(data);
        out.version_major = data[8] >> 4;
        out.version_minor = data[8] & 0xF;
        // device class + color space signatures as u32 — spec facts
        out.device_class = be32(data + 12);
        out.color_space = be32(data + 16);
        out.pcs = be32(data + 20);
        out.tag_count = be32(data + 128);
        if (out.tag_count > 100) return false;
        for (u32 i = 0; i < out.tag_count && i < 32; ++i) {
            const u8* tag = data + 132 + i * 12;
            out.tags[i].signature = be32(tag);
            out.tags[i].offset = be32(tag + 4);
            out.tags[i].size = be32(tag + 8);
        }
        out.valid = true;
        return true;
    }
    bool icc_selftest() noexcept {
        // minimal synthetic icc: 128-byte header + 1 tag
        u8 prof[160] = {};
        prof[0] = 0; prof[1] = 0; prof[2] = 0; prof[3] = 160;
        prof[8] = 0x40;  // v4.0
        prof[36] = 'a'; prof[37] = 'c'; prof[38] = 's'; prof[39] = 'p';
        prof[16] = 'R'; prof[17] = 'G'; prof[18] = 'B';
        prof[20] = 'X'; prof[21] = 'Y'; prof[22] = 'Z';
        prof[128] = 0; prof[131] = 1;  // tag count 1
        prof[132] = 'r'; prof[133] = 'X'; prof[134] = 'Y'; prof[135] = 'Z';
        IccProfile p;
        const bool ok = icc_parse(prof, sizeof prof, p) && p.valid &&
                        p.tag_count == 1 && p.version_major == 4 &&
                        (p.color_space >> 24) == 'R';
        serial::write(ok ? "icc selftest=ok\r\n" : "icc selftest=fail\r\n");
        return ok;
    }
}
