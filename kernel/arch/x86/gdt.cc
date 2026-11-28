#include "kernel/arch/x86/gdt.h"

#include "kernel/serial.hpp"

extern "C" void hype_gdt_load(void* gdtr) noexcept;

namespace hype::x86 {
    namespace {
        struct Tss {
            hcpp::u32 reserved0;
            hcpp::u64 rsp0;
            hcpp::u64 rsp1;
            hcpp::u64 rsp2;
            hcpp::u64 reserved1;
            hcpp::u64 ist[7];
            hcpp::u64 reserved2;
            hcpp::u16 reserved3;
            hcpp::u16 iopb_offset;
        } __attribute__((packed));
        static_assert(sizeof(Tss) == 104);

        struct TssDescriptor {
            hcpp::u16 limit_low;
            hcpp::u16 base_low;
            hcpp::u8 base_mid1;
            hcpp::u8 type_attr;
            hcpp::u8 limit_flags;
            hcpp::u8 base_mid2;
            hcpp::u32 base_high;
            hcpp::u32 reserved;
        } __attribute__((packed));

        struct Gdt {
            hcpp::u64 entries[6];  // null, compat32, kdata, kcode64, udata, ucode64
            TssDescriptor tss;
        } __attribute__((packed));

        struct Gdtr {
            hcpp::u16 limit;
            hcpp::u64 base;
        } __attribute__((packed));

        // Ring0 interrupt stack for ring3-originated traps. With one BSP
        // and no user preemption yet a single dedicated stack is enough;
        // per-cpu/per-process rsp0 switching is part of the process wave.
        constexpr hcpp::u32 rsp0_pages = 4;
        alignas(16) hcpp::u8 rsp0_stack[rsp0_pages * 4096];

        Tss kernel_tss;
        Gdt gdt;
        Gdtr gdtr;

        void encode_tss() noexcept {
            const hcpp::u64 base = reinterpret_cast<hcpp::u64>(&kernel_tss);
            const hcpp::u32 limit = sizeof(Tss) - 1;
            gdt.tss.limit_low = static_cast<hcpp::u16>(limit);
            gdt.tss.base_low = static_cast<hcpp::u16>(base);
            gdt.tss.base_mid1 = static_cast<hcpp::u8>(base >> 16);
            gdt.tss.type_attr = 0x89;  // present, 64-bit available TSS
            gdt.tss.limit_flags = static_cast<hcpp::u8>((limit >> 16) & 0xF);
            gdt.tss.base_mid2 = static_cast<hcpp::u8>(base >> 24);
            gdt.tss.base_high = static_cast<hcpp::u32>(base >> 32);
            gdt.tss.reserved = 0;
        }
    }  // namespace

    void tss_set_rsp0(hcpp::uintptr_t stack_top) noexcept { kernel_tss.rsp0 = stack_top; }

    hcpp::uintptr_t tss_default_rsp0() noexcept {
        return reinterpret_cast<hcpp::uintptr_t>(rsp0_stack) +
               rsp0_pages * 4096;
    }

    void gdt_initialize() noexcept {
        // Encodings copied from the boot GDT; DPL3 variants set bits 45-46.
        gdt.entries[0] = 0;
        gdt.entries[1] = 0x00CF'9A00'0000'FFFFull;  // compat32 (unused, boot parity)
        gdt.entries[2] = 0x00CF'9200'0000'FFFFull;  // kernel data
        gdt.entries[3] = 0x00AF'9A00'0000'FFFFull;  // kernel code64
        gdt.entries[4] = 0x00CF'F200'0000'FFFFull;  // user data, DPL3
        gdt.entries[5] = 0x00AF'FA00'0000'FFFFull;  // user code64, DPL3
        kernel_tss = {};
        kernel_tss.iopb_offset = sizeof(Tss);
        tss_set_rsp0(reinterpret_cast<hcpp::uintptr_t>(rsp0_stack) + sizeof(rsp0_stack));
        encode_tss();
        gdtr.limit = sizeof(Gdt) - 1;
        gdtr.base = reinterpret_cast<hcpp::u64>(&gdt);
        hype_gdt_load(&gdtr);
        serial::write("gdt kernel table loaded tss=ready\r\n");
    }

}  // namespace hype::x86
