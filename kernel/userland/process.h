#pragma once

#include "hcpp/types.hpp"

namespace hype::userland {

    // HypeAI process model (processes wave, step 2). A process owns a
    // per-process address space (vmm clone), a ring3 entry point and a
    // user stack; unlike the smoke test it is a persistent entity with
    // a lifecycle instead of a one-shot iret. Processes still share the
    // kernel half of the page tables — the higher-half split is a
    // documented later milestone.
    enum class ProcessState : hcpp::u8 { Creating, Ready, Running, Exited };

    struct Process {
        hcpp::u32 pid;
        ProcessState state;
        hcpp::uintptr_t address_space;  // PML4 root physical
        hcpp::uintptr_t user_code;      // virtual entry
        hcpp::uintptr_t user_stack_top;
        hcpp::u32 exit_code;
        hcpp::uintptr_t alloc_va;    // bump allocator top for channel_alloc
        hcpp::uintptr_t shared_phys;
        hcpp::uintptr_t code_phys;
        hcpp::uintptr_t stack_phys;
        // Capability bitmask (channels.h cap_*): the gate refuses ops
        // whose bit is cleared. Starts at cap_all; channel_pledge can
        // only clear bits, matching OpenBSD pledge(2) semantics.
        hcpp::u64 caps;
    };

    void process_initialize() noexcept;
    // Creates a process: fresh address space, user code/stack pages
    // mapped inside the clone's user slots. Returns pid or 0.
    hcpp::u32 process_create(const void* code_image, hcpp::size_t code_size) noexcept;
    Process* process_find(hcpp::u32 pid) noexcept;
    hcpp::u32 process_count() noexcept;
    bool process_execute(hcpp::u32 pid) noexcept;
    // Multi-page image creation (hxer userland loader): entry = base+entry_rva.
    hcpp::u32 process_create_image(const void* image, hcpp::size_t image_size,
                                   hcpp::u32 entry_rva) noexcept;
    // Executes on a preemptible scheduler thread (see process.cc).
    hcpp::u32 process_execute_threaded(hcpp::u32 pid) noexcept;
    // Frees every frame the process owns, tears its user slots out of
    // the clone root and releases the address space. Returns false for
    // unknown pid or a process that never ran.
    bool process_destroy(hcpp::u32 pid) noexcept;
    bool process_selftest() noexcept;
    bool process_faultkill_test() noexcept;

}  // namespace hype::userland
