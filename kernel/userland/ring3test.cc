#include "kernel/userland/ring3test.h"

#include "kernel/interrupts/idt.h"
#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"
#include "kernel/serial.hpp"

extern "C" hcpp::u32 hype_ring3_enter(hcpp::uintptr_t user_code,
                                      hcpp::uintptr_t user_stack_top) noexcept;
extern "C" void hype_gate240() noexcept;
extern "C" hcpp::size_t hype_user_copy(void* dst, const void* src, hcpp::size_t count) noexcept;

namespace hype::userland {
    namespace {
        constexpr hcpp::u8 gate_vector = 0xF0;
        constexpr hcpp::u8 gate_type_user = 0xEE;  // present, DPL3, interrupt gate
        constexpr hcpp::uintptr_t user_code_va = 0x0000008000000000ull;
        constexpr hcpp::uintptr_t user_stack_va = 0x0000008000001000ull;
        constexpr hcpp::uintptr_t user_shared_va = 0x0000008000002000ull;
        constexpr hcpp::u32 magic_lo = 0x48595045;  // 'HYPE'
        constexpr hcpp::u32 magic_hi = 0x47415445;  // 'GATE'

        // Position-independent ring3 blob: rbx is patched with the shared
        // page address, then two magic dwords are stored through it,
        // eax=1 (channel_close) and int 0xF0 returns to the kernel.
        //   48 BB <imm64>              mov rbx, imm64
        //   C7 03 45 50 59 48          mov dword [rbx], magic_lo
        //   C7 43 04 45 54 41 47       mov dword [rbx+4], magic_hi
        //   B8 01 00 00 00             mov eax, 1
        //   CD F0                      int 0xF0
        //   EB FE                      jmp $
        constexpr hcpp::u32 blob_size = 31;

        hcpp::u32 build_blob(hcpp::u8* out) noexcept {
            hcpp::u32 i = 0;
            out[i++] = 0x48; out[i++] = 0xBB;
            const hcpp::u64 addr = user_shared_va;
            for (int b = 0; b < 8; ++b) out[i++] = static_cast<hcpp::u8>(addr >> (8 * b));
            out[i++] = 0xC7; out[i++] = 0x03;
            for (int b = 0; b < 4; ++b) out[i++] = static_cast<hcpp::u8>(magic_lo >> (8 * b));
            out[i++] = 0xC7; out[i++] = 0x43; out[i++] = 0x04;
            for (int b = 0; b < 4; ++b) out[i++] = static_cast<hcpp::u8>(magic_hi >> (8 * b));
            out[i++] = 0xB8; out[i++] = 0x01; out[i++] = 0x00; out[i++] = 0x00; out[i++] = 0x00;
            out[i++] = 0xCD; out[i++] = gate_vector;
            out[i++] = 0xEB; out[i++] = 0xFE;
            return i;
        }
    }  // namespace

    bool ring3_smoke_test() noexcept {
        if (!memory::vmm_initialized()) return false;
        interrupts::idt_gate_override(gate_vector, reinterpret_cast<hcpp::uintptr_t>(&hype_gate240),
                                      gate_type_user);

        const hcpp::uintptr_t code_phys = memory::pmm_allocate_pages(1);
        const hcpp::uintptr_t stack_phys = memory::pmm_allocate_pages(1);
        const hcpp::uintptr_t shared_phys = memory::pmm_allocate_pages(1);
        if (code_phys == 0 || stack_phys == 0 || shared_phys == 0) return false;

        const bool mapped = memory::vmm_map_page(user_code_va, code_phys, false, true, true) &&
                            memory::vmm_map_page(user_stack_va, stack_phys, true, true, false) &&
                            memory::vmm_map_page(user_shared_va, shared_phys, true, true, false);
        if (!mapped) return false;

        // Populate the pages through the identity map — kernel-writable
        // regardless of SMAP because these are the same frames at their
        // low physical aliases, not the user virtual addresses.
        hcpp::u8* code = reinterpret_cast<hcpp::u8*>(code_phys);
        for (hcpp::u32 i = 0; i < memory::page_size; ++i) code[i] = 0x90;
        const hcpp::u32 len = build_blob(code);
        (void)len;
        auto* shared = reinterpret_cast<hcpp::u32*>(shared_phys);
        shared[0] = 0;
        shared[1] = 0;

        const hcpp::u32 rc =
            hype_ring3_enter(user_code_va, user_stack_va + memory::page_size);

        // Back in ring0. Verify through the SMAP-aware usercopy for the
        // user mapping, and cross-check the physical alias.
        hcpp::u32 observed[2] = {0, 0};
        (void)hype_user_copy(observed, reinterpret_cast<const void*>(user_shared_va), sizeof(observed));
        const bool ok = rc == 1 && observed[0] == magic_lo && observed[1] == magic_hi &&
                        shared[0] == magic_lo && shared[1] == magic_hi;

        memory::vmm_unmap_page(user_code_va);
        memory::vmm_unmap_page(user_stack_va);
        memory::vmm_unmap_page(user_shared_va);
        memory::pmm_free_pages(code_phys, 1);
        memory::pmm_free_pages(stack_phys, 1);
        memory::pmm_free_pages(shared_phys, 1);

        serial::write("ring3 gate=");
        serial::write(rc == 1 ? "close" : "fail");
        serial::write(" magic=");
        serial::write(ok ? "ok" : "bad");
        serial::write("\r\n");
        return ok;
    }

}  // namespace hype::userland
