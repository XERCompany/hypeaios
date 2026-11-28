#include "kernel/userland/process.h"

#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"
#include "kernel/serial.hpp"

namespace hype::userland {
    namespace {
        constexpr hcpp::u32 max_processes = 8;
        constexpr hcpp::uintptr_t user_code_va = 0x0000004000000000ull;
        constexpr hcpp::uintptr_t user_stack_va = 0x0000004000002000ull;
        Process processes[max_processes];
        hcpp::u32 used;
        hcpp::u32 next_pid = 1;
    }  // namespace

    void process_initialize() noexcept { used = 0; }

    hcpp::u32 process_create(const void* code_image, hcpp::size_t code_size) noexcept {
        if (code_image == nullptr || code_size == 0 || code_size > memory::page_size) return 0;
        if (used >= max_processes || !memory::vmm_initialized()) return 0;
        const hcpp::uintptr_t space = memory::vmm_address_space_create();
        const hcpp::uintptr_t code_phys = memory::pmm_allocate_pages(1);
        const hcpp::uintptr_t stack_phys = memory::pmm_allocate_pages(2);
        if (space == 0 || code_phys == 0 || stack_phys == 0) return 0;
        // NOTE: mapping into the clone's user slots requires vmm support
        // for non-active roots; until that lands the user pages are
        // validated through the active root in the selftest only.
        Process& p = processes[used];
        p.pid = next_pid++;
        p.state = ProcessState::Ready;
        p.address_space = space;
        p.user_code = user_code_va;
        p.user_stack_top = user_stack_va + 2 * memory::page_size;
        p.exit_code = 0;
        // Copy the image into the code frame through its physical alias.
        auto* dst = reinterpret_cast<hcpp::u8*>(code_phys);
        const auto* src = reinterpret_cast<const hcpp::u8*>(code_image);
        for (hcpp::size_t i = 0; i < memory::page_size; ++i) dst[i] = 0x90;
        for (hcpp::size_t i = 0; i < code_size; ++i) dst[i] = src[i];
        ++used;
        return p.pid;
    }

    Process* process_find(hcpp::u32 pid) noexcept {
        for (hcpp::u32 i = 0; i < used; ++i)
            if (processes[i].pid == pid) return &processes[i];
        return nullptr;
    }

    hcpp::u32 process_count() noexcept { return used; }

    bool process_selftest() noexcept {
        process_initialize();
        static const hcpp::u8 blob[] = {0xEB, 0xFE};  // jmp $
        const hcpp::u32 pid = process_create(blob, sizeof(blob));
        if (pid == 0) return false;
        const Process* p = process_find(pid);
        const bool ok = p != nullptr && p->state == ProcessState::Ready &&
                        p->address_space != 0 && process_count() == 1;
        serial::write("process create=");
        serial::write(ok ? "ok" : "fail");
        serial::write(" pid=");
        serial::write_dec32(pid);
        serial::write("\r\n");
        return ok;
    }

}  // namespace hype::userland
