#include "kernel/time/timer.h"
#include "kernel/userland/hxeru.h"

#include "kernel/serial.hpp"
#include "kernel/userland/hxercpp.h"
#include "kernel/userland/hxercppb.h"
#include "kernel/userland/hxerhello.h"
#include "kernel/userland/process.h"

namespace hype::userland {

    HxeruInfo hxeru_probe(const void* image, hcpp::u32 size) noexcept {
        HxeruInfo info{0, 0, false};
        if (image == nullptr || size < 16) return info;
        const auto* h = static_cast<const hcpp::u8*>(image);
        hcpp::u32 magic = 0;
        for (int i = 0; i < 4; ++i) magic |= static_cast<hcpp::u32>(h[i]) << (8 * i);
        auto rd32 = [&](hcpp::u32 off) {
            return static_cast<hcpp::u32>(h[off]) |
                   (static_cast<hcpp::u32>(h[off + 1]) << 8) |
                   (static_cast<hcpp::u32>(h[off + 2]) << 16) |
                   (static_cast<hcpp::u32>(h[off + 3]) << 24);
        };
        if (magic != hxeru_magic) return info;
        info.entry_rva = rd32(4);
        info.image_size = rd32(8);
        const hcpp::u32 flags = rd32(12);
        info.valid = flags == 0 && info.image_size == size &&
                     info.entry_rva < info.image_size;
        return info;
    }

    hcpp::u32 process_create_hxeru(const void* image, hcpp::u32 size) noexcept {
        const HxeruInfo info = hxeru_probe(image, size);
        if (!info.valid) return 0;
        return process_create_image(image, info.image_size, info.entry_rva);
    }

    // Boot proof: the embedded hxerhello program runs as a real process —
    // writes its greeting through channel_write (visible on serial),
    // stores 'HXER1'/'OK!!' magic plus the write count into the shared
    // page through the entry-time rbx ABI, exits via channel_close.
    bool hxeru_selftest() noexcept {
        const hcpp::u32 pid = process_create_hxeru(hxerhello_image, hxerhello_image_size);
        if (pid == 0) {
            serial::write_line("hxer exec=fail create");
            return false;
        }
        const hcpp::u32 rc = process_execute_threaded(pid);
        Process* p = process_find(pid);
        bool magic = false;
        bool write_count = false;
        if (p != nullptr && p->shared_phys != 0) {
            const auto* s = reinterpret_cast<const hcpp::u32*>(p->shared_phys);
            magic = s[0] == 0x48584552 && s[1] == 0x4F4B2121;
            write_count = s[2] >= 20;  // greeting length lower bound
        }
        const bool destroyed = process_destroy(pid);
        const bool ok = rc == 1 && magic && write_count && destroyed;
        serial::write("hxer exec=");
        serial::write(rc == 1 ? "ok" : "fail");
        serial::write(" magic=");
        serial::write(magic ? "ok" : "fail");
        serial::write(" write=");
        serial::write(write_count ? "ok" : "fail");

        // C++ proof: hxercpp is a clang-compiled HypeAICode++ program
        // (channel/print/heap userland surface) linked flat and run as
        // a ring3 process - it writes its greeting through channel_write,
        // exercises the userland heap over channel alloc/free and stores
        // 'XPCC'/'HEAP'/done proof values into the shared page.
        bool cpp_ok = false;
        const hcpp::u32 pid2 = process_create_hxeru(hxercpp_image, hxercpp_image_size);
        if (pid2 != 0) {
            const hcpp::u32 rc2 = process_execute_threaded(pid2);
            Process* q = process_find(pid2);
            if (rc2 == 1 && q != nullptr && q->shared_phys != 0) {
                const auto* s2 = reinterpret_cast<const hcpp::u32*>(q->shared_phys);
                cpp_ok = s2[0] == 0x58504343 && s2[1] == 0x48454150 && s2[2] == 1 &&
                         s2[3] == 0x4F424A21;  // string/vector object lifecycle
            }
            cpp_ok = cpp_ok && process_destroy(pid2);
        }
        // Second compiled program: distinct hcpp source, distinct
        // proofs, same pipeline - proves the toolchain is general,
        // not a single hardcoded binary.
        bool cppb_ok = false;
        const hcpp::u32 pid3 = process_create_hxeru(hxercppb_image, hxercppb_image_size);
        if (pid3 != 0) {
            const hcpp::u32 rc3 = process_execute_threaded(pid3);
            Process* r = process_find(pid3);
            if (rc3 == 1 && r != nullptr && r->shared_phys != 0) {
                const auto* s3 = reinterpret_cast<const hcpp::u32*>(r->shared_phys);
                cppb_ok = s3[0] == 0x58504342 && s3[1] == 0x48454150 &&
                          s3[2] == 1 && s3[3] == 0x4F424A21;
            }
            cppb_ok = cppb_ok && process_destroy(pid3);
        }
        serial::write(" cpp=");
        serial::write(cpp_ok ? "ok" : "fail");
        serial::write(" cppb=");
        serial::write(cppb_ok ? "ok" : "fail");
        serial::write(ok && cpp_ok && cppb_ok ? "\r\n" : " cleanup=fail\r\n");
        return ok && cpp_ok && cppb_ok;
    }

}  // namespace hype::userland
