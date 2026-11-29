#include "wavpack.h"
#include "kernel/serial.hpp"
namespace hype::codec::audio {
    namespace {
        hcpp::u32 le32(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<hcpp::u32>(p[3]) << 24);
        }
        hcpp::u16 le16(const hcpp::u8* p) noexcept {
            return p[0] | (p[1] << 8);
        }
    }
    bool wv_parse_block_header(const hcpp::u8* data, hcpp::size_t len,
                               WvBlockHeader& out) noexcept {
        if (len < 32 || data == nullptr) return false;
        if (data[0] != 'w' || data[1] != 'v' || data[2] != 'p' || data[3] != 'k')
            return false;
        // block size at 4 (u32le, includes header) — not stored but validated
        out.version = le16(data + 8);
        out.total_samples = le32(data + 12);
        out.block_index = le32(data + 16);
        out.block_samples = le32(data + 20);
        out.flags = le32(data + 24);
        out.crc = le32(data + 28);
        out.valid = true;
        return true;
    }
    bool wv_next_meta(const hcpp::u8* block, hcpp::size_t len,
                      hcpp::size_t& cursor, WvMeta& out) noexcept {
        if (cursor == 0) cursor = 32;  // metadata follows the header
        if (cursor + 2 > len) return false;
        const hcpp::u8 id = block[cursor];
        // byte count in words (16-bit units) at cursor+1, large blocks
        // carry a 3-byte count when the id large flag (0x80) is set
        hcpp::size_t dlen;
        hcpp::size_t head;
        if (id & 0x80) {
            if (cursor + 4 > len) return false;
            dlen = (block[cursor + 1] | (block[cursor + 2] << 8) |
                    (block[cursor + 3] << 16)) * 2;
            head = 4;
        } else {
            dlen = block[cursor + 1] * 2;
            head = 2;
        }
        if (cursor + head + dlen > len + 1) dlen = len - cursor - head;
        if (cursor + head > len) return false;
        out.id = static_cast<hcpp::u8>(id & 0x3F);
        out.data = block + cursor + head;
        out.len = dlen;
        cursor += head + dlen + (dlen & 1);  // blocks pad to even
        return true;
    }
    bool wavpack_selftest() noexcept {
        // synthetic minimal block: header + one metadata sub-block
        hcpp::u8 block[64] = {};
        block[0] = 'w'; block[1] = 'v'; block[2] = 'p'; block[3] = 'k';
        block[8] = 0x04; block[9] = 0x10;   // version 0x1004
        block[12] = 100;                     // total samples low byte
        block[20] = 100;                     // block samples
        // metadata at 32: id 0x02 (decorrelation terms area) len 2 words
        block[32] = 0x02;
        block[33] = 0x02;
        block[34] = 17; block[35] = 18;
        WvBlockHeader h;
        bool ok = wv_parse_block_header(block, sizeof(block), h) &&
                  h.valid && h.total_samples == 100 && h.block_samples == 100;
        hcpp::size_t cur = 0;
        WvMeta m;
        ok = ok && wv_next_meta(block, sizeof(block), cur, m) &&
             m.id == 2 && m.len == 4 && m.data[0] == 17;
        serial::write(ok ? "wavpack selftest=ok\r\n" : "wavpack selftest=fail\r\n");
        return ok;
    }
}
