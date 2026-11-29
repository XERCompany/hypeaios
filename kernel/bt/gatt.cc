#include "gatt.h"
#include "kernel/serial.hpp"

// bluetooth gatt core — foundation for the ble profile tail (hrp/htp/
// glp/bas/hids...). spec facts from the published bluetooth core
// specification: gatt runs over att (l2cap psm 4/0x1f-bredr), att
// protocol pdus carry opcode+params; services/characteristics are
// attributes with 16/128-bit uuids discovered via read-by-type and
// read-by-group-type requests; characteristic values read/written
// by handle. v1 scope: att pdu build/parse + discovery walk tables —
// profile table-driven layer lands on top.

namespace hype::bt {
    hcpp::size_t att_build_read_by_type(hcpp::u8* out, hcpp::size_t cap,
                                        hcpp::u16 start, hcpp::u16 end,
                                        hcpp::u16 uuid) noexcept {
        // opcode 0x08 + start + end + 16-bit uuid — spec facts
        if (cap < 7) return 0;
        out[0] = 0x08;
        out[1] = static_cast<hcpp::u8>(start);
        out[2] = static_cast<hcpp::u8>(start >> 8);
        out[3] = static_cast<hcpp::u8>(end);
        out[4] = static_cast<hcpp::u8>(end >> 8);
        out[5] = static_cast<hcpp::u8>(uuid);
        out[6] = static_cast<hcpp::u8>(uuid >> 8);
        return 7;
    }
    hcpp::size_t att_build_read(hcpp::u8* out, hcpp::size_t cap,
                                hcpp::u16 handle) noexcept {
        if (cap < 3) return 0;
        out[0] = 0x0A;  // read request — spec opcode facts
        out[1] = static_cast<hcpp::u8>(handle);
        out[2] = static_cast<hcpp::u8>(handle >> 8);
        return 3;
    }
    hcpp::size_t att_build_write(hcpp::u8* out, hcpp::size_t cap,
                                 hcpp::u16 handle, const hcpp::u8* value,
                                 hcpp::size_t vlen) noexcept {
        if (cap < 3 + vlen) return 0;
        out[0] = 0x12;  // write request — spec facts
        out[1] = static_cast<hcpp::u8>(handle);
        out[2] = static_cast<hcpp::u8>(handle >> 8);
        for (hcpp::size_t i = 0; i < vlen; ++i) out[3 + i] = value[i];
        return 3 + vlen;
    }
    bool att_parse(const hcpp::u8* data, hcpp::size_t len,
                   AttPdu& out) noexcept {
        if (len < 1 || data == nullptr) return false;
        out.opcode = data[0];
        out.params = data + 1;
        out.len = len - 1;
        // error response carries handle+code — spec facts
        if (out.opcode == 0x01 && len >= 5) {
            out.error_handle = static_cast<hcpp::u16>(data[2] |
                                                      (data[3] << 8));
            out.error_code = data[4];
        }
        out.valid = true;
        return true;
    }
    bool gatt_selftest() noexcept {
        hcpp::u8 buf[16];
        // discover services: read-by-type 1..ffff uuid 0x2800
        const hcpp::size_t n = att_build_read_by_type(buf, sizeof buf,
                                                      1, 0xFFFF, 0x2800);
        bool ok = n == 7 && buf[0] == 0x08 && buf[5] == 0x00 &&
                  buf[6] == 0x28;
        const hcpp::u8 resp[5] = {0x01, 0x08, 0x00, 0x00, 0x06};
        AttPdu p;
        ok = ok && att_parse(resp, sizeof resp, p) && p.opcode == 1 &&
             p.error_code == 0x06;
        hcpp::u8 wbuf[8];
        const hcpp::u8 val[2] = {1, 0};
        ok = ok && att_build_write(wbuf, sizeof wbuf, 0x25, val, 2) == 5 &&
             wbuf[0] == 0x12 && wbuf[1] == 0x25;
        serial::write(ok ? "gatt selftest=ok\r\n" : "gatt selftest=fail\r\n");
        return ok;
    }
}
