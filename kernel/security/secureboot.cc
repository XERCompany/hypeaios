#include "kernel/security/secureboot.h"

#include "hcpp/ecdsa.hpp"
#include "hcpp/memory.hpp"
#include "hcpp/sha256.hpp"
#include "kernel/pci/pci.h"
#include "kernel/serial.hpp"

namespace hype::security {
    namespace {
        constexpr hcpp::size_t max_gpu_reports = 8;
        SecureBootStatus status{};
        GpuSignatureReport gpu_reports[max_gpu_reports];
        hcpp::size_t gpu_report_count;

        bool trusted_vendor(hcpp::u16 vendor) noexcept {
            switch (vendor) {
                case 0x1002:  // AMD
                case 0x10de:  // NVIDIA
                case 0x1234:  // QEMU/Bochs display (development trusted)
                case 0x15ad:  // VMware
                case 0x1af4:  // VirtIO
                case 0x8086:  // Intel
                    return true;
                default:
                    return false;
            }
        }

        bool checksum_range(const volatile hcpp::u8* rom, hcpp::size_t bytes) noexcept {
            hcpp::u8 sum = 0;
            for (hcpp::size_t i = 0; i < bytes; ++i) sum = static_cast<hcpp::u8>(sum + rom[i]);
            return sum == 0;
        }

        void scan_gpu(const pci::PciDevice& device) noexcept {
            if (gpu_report_count >= max_gpu_reports) return;
            GpuSignatureReport report{};
            report.present = true;
            report.vendor_id = device.vendor_id;
            report.device_id = device.device_id;
            report.trusted_vendor = trusted_vendor(device.vendor_id);

            const hcpp::u32 rom_reg = pci::config_read32(device.bus, device.slot, device.function, 0x30);
            const hcpp::u32 rom_base = rom_reg & 0xFFFFF800u;
            if (rom_base != 0 && rom_base < 0x100000000u) {
                report.rom_present = true;
                report.rom_base = rom_base;
                const auto* rom = reinterpret_cast<const volatile hcpp::u8*>(rom_base);
                report.header_signature_valid = rom[0] == 0x55 && rom[1] == 0xAA;
                if (report.header_signature_valid) {
                    const hcpp::size_t rom_bytes = static_cast<hcpp::size_t>(rom[2]) * 512u;
                    const hcpp::u32 pcir_offset =
                        static_cast<hcpp::u32>(rom[0x18]) | (static_cast<hcpp::u32>(rom[0x19]) << 8);
                    if (pcir_offset + 24 < rom_bytes) {
                        const volatile hcpp::u8* pcir = rom + pcir_offset;
                        report.pcir_signature_valid =
                            pcir[0] == 'P' && pcir[1] == 'C' && pcir[2] == 'I' && pcir[3] == 'R';
                        const hcpp::u16 rom_vendor = static_cast<hcpp::u16>(pcir[4] | (pcir[5] << 8));
                        const hcpp::u16 rom_device = static_cast<hcpp::u16>(pcir[6] | (pcir[7] << 8));
                        report.identity_match = rom_vendor == device.vendor_id && rom_device == device.device_id;
                    }
                    report.checksum_valid = rom_bytes != 0 && checksum_range(rom, rom_bytes);
                }
            }

            // A PCIR ROM is a firmware-structure verification, not a vendor
            // cryptographic signature. When no ROM exists, a trusted PCI
            // identity alone is reported but never counted as verified.
            report.verified = report.header_signature_valid && report.pcir_signature_valid && report.checksum_valid &&
                              report.identity_match && report.trusted_vendor;
            gpu_reports[gpu_report_count++] = report;
        }
    }  // namespace

    void secureboot_initialize(const BootInfo& boot_info) noexcept {
        status = {};
        const hcpp::u8 flags = bootinfo_secure_flags(boot_info);
        status.uefi_path = (flags & secure_flag_uefi_path) != 0;
        status.firmware_secure_boot = (flags & secure_flag_firmware_secure_boot) != 0;
        status.setup_mode = (flags & secure_flag_setup_mode) != 0;
        status.kernel_trust = bootinfo_kernel_trust(boot_info);
        status.kernel_signed =
            status.kernel_trust == ImageTrust::SignatureVerified || status.kernel_trust == ImageTrust::Invalid;
        status.kernel_signature_valid = status.kernel_trust == ImageTrust::SignatureVerified;
        status.kernel_measured = secureboot_measure_kernel(boot_info);
        gpu_report_count = 0;
        secureboot_scan_gpu_signatures();
        status.initialized = true;
    }

    const SecureBootStatus& secureboot_status() noexcept { return status; }

    bool secureboot_verify_signed_image(const void* image, hcpp::size_t image_size) noexcept {
        if (image == nullptr || image_size < sizeof(SecureImageTrailer) + 1) return false;
        const auto* bytes = static_cast<const hcpp::u8*>(image);
        const auto& trailer =
            *reinterpret_cast<const SecureImageTrailer*>(bytes + image_size - sizeof(SecureImageTrailer));
        if (trailer.magic != secure_image_magic || trailer.version != secure_image_version ||
            trailer.algorithm != secure_image_ecdsa_p256_sha256)
            return false;
        if (trailer.payload_size + sizeof(SecureImageTrailer) != image_size) return false;
        if (!secure_equal64(trailer.public_key, secure_dev_public_key)) return false;

        hcpp::u8 digest[32];
        hcpp::sha256(bytes, trailer.payload_size, digest);
        if (!secure_equal32(digest, trailer.payload_hash)) {
            secure_zero(digest, sizeof(digest));
            return false;
        }
        const bool valid =
            hcpp::ecdsa_p256_verify(trailer.public_key, digest, trailer.signature_r, trailer.signature_s);
        secure_zero(digest, sizeof(digest));
        return valid;
    }

    bool secureboot_measure_kernel(const BootInfo& boot_info) noexcept {
        if (boot_info.kernel_physical == 0 || boot_info.kernel_size == 0) return false;
        hcpp::u8 digest[32];
        hcpp::sha256(reinterpret_cast<const void*>(boot_info.kernel_physical), boot_info.kernel_size, digest);
        for (hcpp::u8 i = 0; i < 8; ++i) status.kernel_measurement_prefix[i] = digest[i];
        secure_zero(digest, sizeof(digest));
        return true;
    }

    hcpp::size_t secureboot_scan_gpu_signatures() noexcept {
        gpu_report_count = 0;
        for (hcpp::size_t i = 0; i < max_gpu_reports; ++i) gpu_reports[i] = {};
        const pci::PciDevice* devices = pci::devices();
        for (hcpp::size_t i = 0; i < pci::device_count() && gpu_report_count < max_gpu_reports; ++i) {
            if (devices[i].class_code == 0x03) scan_gpu(devices[i]);
        }
        return gpu_report_count;
    }

    hcpp::size_t secureboot_gpu_report_count() noexcept { return gpu_report_count; }

    const GpuSignatureReport* secureboot_gpu_report(hcpp::size_t index) noexcept {
        return index < gpu_report_count ? &gpu_reports[index] : nullptr;
    }

    bool secureboot_selftest() noexcept { return hcpp::sha256_selftest() && hcpp::ecdsa_selftest(); }

}  // namespace hype::security
