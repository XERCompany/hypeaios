#include "kernel/time/timer.h"
#include "kernel/userland/hxeru.h"

#include "kernel/serial.hpp"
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
        serial::write(ok ? "\r\n" : " cleanup=fail\r\n");
        return ok;
    }

}  // namespace hype::userland
