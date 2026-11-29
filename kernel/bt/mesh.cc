#include "mesh.h"
#include "kernel/serial.hpp"

// bluetooth mesh network layer — per the bluetooth mesh profile
// specification (the 314-page document harvested in research):
// network pdu header ivi(1)+nid(7), ctl(1)+ttl(7), seq(24), src(16),
// dst(16) then transport payload + netmic (4 or 8 bytes by ctl).
// addressing: unicast 0x0001-0x7fff, group 0xc000-0xffff,
// virtual by uuid hash — spec facts. relay/proxy/friend/low-power
// node roles are documented in the spec; v1 scope: pdu framing
// and addressing classification — crypto (aes-ccm network key,
// privacy obfuscation) binds in the depth iteration.

namespace hype::bt {
    hcpp::size_t mesh_build_pdu(hcpp::u8* out, hcpp::size_t cap,
                                hcpp::u8 nid, bool ctl, hcpp::u8 ttl,
                                hcpp::u32 seq, hcpp::u16 src, hcpp::u16 dst,
                                const hcpp::u8* payload, hcpp::size_t plen) noexcept {
        hcpp::size_t mic = ctl ? 8 : 4;
        if (cap < 9 + plen + mic) return 0;
        out[0] = static_cast<hcpp::u8>(nid & 0x7f);  // ivi 0 v1
        out[1] = static_cast<hcpp::u8>((ctl ? 0x80 : 0) | (ttl & 0x7f));
        out[2] = static_cast<hcpp::u8>(seq >> 16);
        out[3] = static_cast<hcpp::u8>(seq >> 8);
        out[4] = static_cast<hcpp::u8>(seq);
        out[5] = static_cast<hcpp::u8>(src >> 8);
        out[6] = static_cast<hcpp::u8>(src);
        out[7] = static_cast<hcpp::u8>(dst >> 8);
        out[8] = static_cast<hcpp::u8>(dst);
        for (hcpp::size_t i = 0; i < plen; ++i) out[9 + i] = payload[i];
        return 9 + plen + mic;  // mic zeroed by crypto layer
    }
    MeshAddrClass mesh_classify_addr(hcpp::u16 addr) noexcept {
        if (addr == 0) return MeshAddrClass::Unassigned;
        if (addr < 0x8000) return MeshAddrClass::Unicast;
        if (addr < 0xc000) return MeshAddrClass::Virtual;
        return MeshAddrClass::Group;  // spec fact ranges
    }
    bool mesh_parse_pdu(const hcpp::u8* data, hcpp::size_t len,
                        MeshPdu& out) noexcept {
        if (len < 9 + 4 || data == nullptr) return false;
        out.nid = data[0] & 0x7f;
        out.ctl = (data[1] & 0x80) != 0;
        out.ttl = data[1] & 0x7f;
        out.seq = (static_cast<hcpp::u32>(data[2]) << 16) |
                  (static_cast<hcpp::u32>(data[3]) << 8) | data[4];
        out.src = static_cast<hcpp::u16>((data[5] << 8) | data[6]);
        out.dst = static_cast<hcpp::u16>((data[7] << 8) | data[8]);
        hcpp::size_t mic = out.ctl ? 8 : 4;
        if (len < 9 + mic) return false;
        out.payload = data + 9;
        out.len = len - 9 - mic;
        out.valid = true;
        return true;
    }
    bool mesh_selftest() noexcept {
        hcpp::u8 buf[64];
        const hcpp::u8 pl[3] = {7, 7, 7};
        hcpp::size_t n = mesh_build_pdu(buf, sizeof buf, 0x22, false, 10,
                                        0xabcdef, 0x0001, 0xc001, pl, 3);
        MeshPdu p;
        bool ok = n == 16 && mesh_parse_pdu(buf, n, p) && p.valid &&
                  p.nid == 0x22 && p.seq == 0xabcdef && p.src == 1 &&
                  mesh_classify_addr(p.dst) == MeshAddrClass::Group &&
                  mesh_classify_addr(0x0001) == MeshAddrClass::Unicast &&
                  p.len == 3;
        serial::write(ok ? "mesh selftest=ok\r\n" :
                           "mesh selftest=fail\r\n");
        return ok;
    }
}
