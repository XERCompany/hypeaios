#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // bluetooth mesh network layer — see mesh.cc for spec citations
    enum class MeshAddrClass { Unassigned, Unicast, Virtual, Group };
    struct MeshPdu {
        hcpp::u8 nid = 0;
        bool ctl = false;
        hcpp::u8 ttl = 0;
        hcpp::u32 seq = 0;
        hcpp::u16 src = 0;
        hcpp::u16 dst = 0;
        const hcpp::u8* payload = nullptr;
        hcpp::size_t len = 0;
        bool valid = false;
    };
    hcpp::size_t mesh_build_pdu(hcpp::u8* out, hcpp::size_t cap,
                                hcpp::u8 nid, bool ctl, hcpp::u8 ttl,
                                hcpp::u32 seq, hcpp::u16 src, hcpp::u16 dst,
                                const hcpp::u8* payload, hcpp::size_t plen) noexcept;
    MeshAddrClass mesh_classify_addr(hcpp::u16 addr) noexcept;
    bool mesh_parse_pdu(const hcpp::u8* data, hcpp::size_t len,
                        MeshPdu& out) noexcept;
    bool mesh_selftest() noexcept;
}
