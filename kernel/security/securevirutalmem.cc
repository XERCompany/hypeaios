#include "kernel/security/securevirutalmem.h"

#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"

namespace hype::security {
    namespace {
        constexpr hcpp::size_t max_regions = 16;
        struct Region {
            hcpp::uintptr_t base;
            hcpp::uintptr_t physical;
            hcpp::size_t pages;
            hcpp::u32 flags;
            hcpp::u32 owner;
            bool used;
        };
        Region regions[max_regions];
        SecureVirtualMemoryInfo info{};

        Region* find(hcpp::uintptr_t base) noexcept {
            for (auto& region : regions)
                if (region.used && region.base == base) return &region;
            return nullptr;
        }
        Region* find_containing(hcpp::uintptr_t address) noexcept {
            for (auto& region : regions) {
                if (!region.used) continue;
                const hcpp::uintptr_t end = region.base + region.pages * memory::page_size;
                if (address >= region.base && address < end) return &region;
            }
            return nullptr;
        }
        Region* free_slot() noexcept {
            for (auto& region : regions)
                if (!region.used) return &region;
            return nullptr;
        }
    }  // namespace

    void secure_vmem_initialize() noexcept {
        for (auto& region : regions) region = {};
        info = {};
        info.initialized = memory::vmm_initialized();
    }

    bool secure_vmem_map_region(hcpp::uintptr_t virtual_base, hcpp::size_t pages, hcpp::u32 flags,
                                hcpp::u32 owner) noexcept {
        if (!info.initialized || pages == 0 || (virtual_base % memory::page_size) != 0 || find(virtual_base) != nullptr)
            return false;
        Region* slot = free_slot();
        if (slot == nullptr) return false;
        const hcpp::uintptr_t physical = memory::pmm_allocate_pages(pages);
        if (physical == 0) return false;
        const bool writable = (flags & secure_vmem_write) != 0;
        const bool user = (flags & secure_vmem_user) != 0;
        hcpp::size_t mapped = 0;
        for (; mapped < pages; ++mapped) {
            if (!memory::vmm_map_page(virtual_base + mapped * memory::page_size, physical + mapped * memory::page_size,
                                      writable, user)) {
                break;
            }
        }
        if (mapped != pages) {
            for (hcpp::size_t i = 0; i < mapped; ++i) memory::vmm_unmap_page(virtual_base + i * memory::page_size);
            memory::pmm_free_pages(physical, pages);
            return false;
        }
        *slot = {};
        slot->base = virtual_base;
        slot->physical = physical;
        slot->pages = pages;
        slot->flags = flags | secure_vmem_read;
        slot->owner = owner;
        slot->used = true;
        ++info.regions_mapped;
        if ((slot->flags & secure_vmem_sealed) != 0) ++info.regions_sealed;
        return true;
    }

    bool secure_vmem_unmap_region(hcpp::uintptr_t virtual_base) noexcept {
        Region* region = find(virtual_base);
        if (region == nullptr) return false;
        if ((region->flags & secure_vmem_sealed) != 0) {
            ++info.violations;
            return false;
        }
        for (hcpp::size_t i = 0; i < region->pages; ++i) memory::vmm_unmap_page(region->base + i * memory::page_size);
        memory::pmm_free_pages(region->physical, region->pages);
        if ((region->flags & secure_vmem_sealed) != 0) --info.regions_sealed;
        --info.regions_mapped;
        *region = {};
        return true;
    }

    bool secure_vmem_seal_region(hcpp::uintptr_t virtual_base) noexcept {
        Region* region = find(virtual_base);
        if (region == nullptr) return false;
        if ((region->flags & secure_vmem_sealed) == 0) {
            region->flags |= secure_vmem_sealed;
            ++info.regions_sealed;
        }
        return true;
    }

    bool secure_vmem_validate_access(hcpp::uintptr_t address, bool write, bool user) noexcept {
        const Region* region = find_containing(address);
        if (region == nullptr) {
            ++info.violations;
            return false;
        }
        if (write && (region->flags & secure_vmem_write) == 0) {
            ++info.violations;
            return false;
        }
        if (user && (region->flags & secure_vmem_user) == 0) {
            ++info.violations;
            return false;
        }
        return memory::vmm_translate(address) != 0;
    }

    hcpp::uintptr_t secure_vmem_translate(hcpp::uintptr_t address) noexcept { return memory::vmm_translate(address); }

    const SecureVirtualMemoryInfo& secure_vmem_info() noexcept { return info; }

    bool secure_vmem_selftest() noexcept {
        constexpr hcpp::uintptr_t base = 0x0000002000000000ull;
        if (!secure_vmem_map_region(base, 1, secure_vmem_read | secure_vmem_write, 1)) return false;
        auto* value = reinterpret_cast<volatile hcpp::u64*>(base);
        *value = 0x5356434f52454d45ull;
        const bool write_ok = *value == 0x5356434f52454d45ull && secure_vmem_validate_access(base, true, false);
        const bool user_denied = !secure_vmem_validate_access(base, false, true);
        const bool sealed = secure_vmem_seal_region(base);
        const bool unmap_denied = !secure_vmem_unmap_region(base);
        // The selftest deliberately leaves one sealed page mapped: sealing is
        // intentionally irreversible in this kernel-security model.
        info.selftest_passed = write_ok && user_denied && sealed && unmap_denied;
        return info.selftest_passed;
    }

}  // namespace hype::security
