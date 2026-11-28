#include "kernel/arch/x86/hardening.h"

#include "kernel/arch/x86/cpu.h"
#include "kernel/arch/x86/cpuid.h"

extern "C" hcpp::u8 hype_smap_active;
#include "kernel/serial.hpp"

namespace hype::x86 {
    namespace {
        constexpr hcpp::u32 msr_efer = 0xC0000080;
        constexpr hcpp::u64 efer_nxe = 1ull << 11;
        constexpr hcpp::u64 cr4_smep = 1ull << 20;
        constexpr hcpp::u64 cr4_smap = 1ull << 21;
        constexpr hcpp::u64 cr0_wp = 1ull << 16;
        constexpr hcpp::u32 cpuid7_smep = 1u << 7;
        constexpr hcpp::u32 cpuid7_smap = 1u << 20;
        HardeningInfo info{};
    }  // namespace

    void hardening_initialize() noexcept {
        cpuid_initialize();
        if (cpuid_has(CpuFeature::Nx)) {
            hype_cpu_write_msr(msr_efer, hype_cpu_read_msr(msr_efer) | efer_nxe);
            info.nxe = (hype_cpu_read_msr(msr_efer) & efer_nxe) != 0;
        }
        hcpp::u64 cr4 = hype_cpu_read_cr4();
        const hcpp::u32 leaf7 = cpuid_features().leaf7_ebx;
        if ((leaf7 & cpuid7_smep) != 0) cr4 |= cr4_smep;
        if ((leaf7 & cpuid7_smap) != 0) {
            cr4 |= cr4_smap;
            hype_smap_active = 1;
        }
        hype_cpu_write_cr4(cr4);
        cr4 = hype_cpu_read_cr4();
        info.smep = (cr4 & cr4_smep) != 0;
        info.smap = (cr4 & cr4_smap) != 0;

        hcpp::u64 cr0 = hype_cpu_read_cr0();
        if ((cr0 & cr0_wp) == 0) hype_cpu_write_cr0(cr0 | cr0_wp);
        info.cr0_wp = (hype_cpu_read_cr0() & cr0_wp) != 0;

        serial::write("hardening nxe=");
        serial::write_dec32(info.nxe ? 1 : 0);
        serial::write(" smep=");
        serial::write_dec32(info.smep ? 1 : 0);
        serial::write(" smap=");
        serial::write_dec32(info.smap ? 1 : 0);
        serial::write(" wp=");
        serial::write_dec32(info.cr0_wp ? 1 : 0);
        serial::write("\r\n");
    }

    const HardeningInfo& hardening_info() noexcept { return info; }

}  // namespace hype::x86
