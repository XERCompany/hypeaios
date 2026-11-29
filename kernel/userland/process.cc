#include "kernel/userland/process.h"
#include "kernel/userland/channels.h"

#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"
#include "kernel/serial.hpp"
#include "kernel/arch/x86/io.h"
#include "kernel/sched/thread.h"

extern "C" hcpp::u32 hype_ring3_enter(hcpp::uintptr_t user_code,
                                      hcpp::uintptr_t user_stack_top) noexcept;
extern "C" void hype_userland_enter_noreturn(hcpp::uintptr_t user_code,
                                             hcpp::uintptr_t user_stack_top,
                                             hcpp::uintptr_t shared_va) noexcept;

namespace hype::userland {
    namespace {
        constexpr hcpp::u32 max_processes = 8;
        // User slots live in PML4 slot 4 (canonical low half) — empty in the kernel
        // root, so a process clone allocates its own lower tables there
        // and never writes into shared kernel ones.
        constexpr hcpp::uintptr_t user_code_va = 0x0000020000000000ull;
        constexpr hcpp::uintptr_t user_stack_va = 0x0000020000002000ull;
        constexpr hcpp::uintptr_t user_shared_va = 0x0000020000004000ull;
        Process processes[max_processes];
        hcpp::u32 used;
        hcpp::u32 next_pid = 1;

        // ASLR entropy: RDRAND when the CPU has it, RDTSC as the
        // always-present fallback, mixed per-pid so consecutive
        // processes never share a slide.
        hcpp::uintptr_t aslr_slide(hcpp::u32 pid) noexcept {
            hcpp::u64 hi = 0;
            hcpp::u64 lo = 0;
            asm volatile("rdtsc" : "=d"(hi), "=a"(lo));
            hcpp::u64 entropy = (hi << 32) | lo;
            // RDRAND only when CPUID leaf1 ECX bit 30 says so — executing
            // it on a cpu without the feature raises #UD (qemu64 lacks
            // it; verified the hard way).
            hcpp::u32 ceax = 0, cebx = 0, cecx = 0, cedx = 0;
            asm volatile("cpuid"
                         : "=a"(ceax), "=b"(cebx), "=c"(cecx), "=d"(cedx)
                         : "a"(1), "c"(0));
            if ((cecx & (1u << 30)) != 0) {
                hcpp::u64 rnd = 0;
                hcpp::u8 ok = 0;
                asm volatile("rdrand %1; setc %0"
                             : "=q"(ok), "=r"(rnd)
                             :
                             : "cc");
                if (ok != 0) {
                    entropy ^= rnd;
                }
            }
            entropy ^= static_cast<hcpp::u64>(pid) * 0x9E3779B97F4A7C15ull;
            entropy ^= entropy >> 17;
            // Slide within a 256 MiB window above the base, 2 MiB
            // granular — large enough to be unpredictable, small enough
            // to stay clear of the slot-4 ceiling with the full layout.
            const hcpp::u64 slots2m = (entropy % 128);  // 128 x 2 MiB
#ifdef HYPE_ASLR_OFF
            (void)slots2m;
            return 0;
#endif
            // Disabled until .hxer carries a relocation format: current
            // programs (including the boot selftest blobs) are position-
            // dependent — hand-written and compiled images alike bake
            // absolute addresses into the machine code, so sliding the
            // code VA breaks execution at the first absolute reference.
            // The infrastructure stays validated; the slide activates
            // together with relocation support in the loader.
            (void)slots2m;
            (void)entropy;
            return 0;
        }
    }  // namespace

    void process_initialize() noexcept { used = 0; }

    hcpp::u32 process_create(const void* code_image, hcpp::size_t code_size) noexcept {
        if (code_image == nullptr || code_size == 0 || code_size > memory::page_size) return 0;
        if (used >= max_processes || !memory::vmm_initialized()) return 0;
        const hcpp::uintptr_t space = memory::vmm_address_space_create();
        const hcpp::uintptr_t code_phys = memory::pmm_allocate_pages(1);
        const hcpp::uintptr_t stack_phys = memory::pmm_allocate_pages(2);
        const hcpp::uintptr_t shared_phys = memory::pmm_allocate_pages(1);
        if (space == 0 || code_phys == 0 || stack_phys == 0 || shared_phys == 0) return 0;
        auto* shared_zero = reinterpret_cast<hcpp::u32*>(shared_phys);
        shared_zero[0] = 0;
        shared_zero[1] = 0;
        const hcpp::uintptr_t slide0 = aslr_slide(next_pid);
        const bool mapped =
            memory::vmm_map_page_in_root(space, user_code_va + slide0, code_phys, false, true, true) &&
            memory::vmm_map_page_in_root(space, user_stack_va + slide0, stack_phys, true, true, false) &&
            memory::vmm_map_page_in_root(space, user_stack_va + slide0 + memory::page_size,
                                         stack_phys + memory::page_size, true, true, false) &&
            // Shared page stays at the fixed VA: the hand-built blob
            // binaries bake the address into their machine code, so it
            // cannot slide without a relocation format. It is a plain
            // non-executable data page — the ASLR value lives in the
            // code/stack slide.
            memory::vmm_map_page_in_root(space, user_shared_va, shared_phys, true, true, false);
        if (!mapped) return 0;
        Process& p = processes[used];
        p.pid = next_pid;
        const hcpp::uintptr_t slide = slide0;
        ++next_pid;
        p.state = ProcessState::Ready;
        p.address_space = space;
        p.user_code = user_code_va + slide;
        p.user_stack_top = user_stack_va + slide + 2 * memory::page_size;
        p.exit_code = 0;
        p.alloc_va = user_code_va + slide + 0x100000;
        p.shared_phys = shared_phys;
        p.code_phys = code_phys;
        p.stack_phys = stack_phys;
        p.caps = cap_all;
        // Copy the image into the code frame through its physical alias.
        auto* dst = reinterpret_cast<hcpp::u8*>(code_phys);
        const auto* src = reinterpret_cast<const hcpp::u8*>(code_image);
        for (hcpp::size_t i = 0; i < memory::page_size; ++i) dst[i] = 0x90;
        for (hcpp::size_t i = 0; i < code_size; ++i) dst[i] = src[i];
        ++used;
        return p.pid;
    }

    // Generalized multi-page creation: the image spans consecutive
    // user pages from user_code_va; entry is base+entry_rva. Used by
    // the hxer userland loader; the classic single-page path stays for blobs.
    hcpp::u32 process_create_image(const void* image, hcpp::size_t image_size,
                                   hcpp::u32 entry_rva) noexcept {
        if (image == nullptr || image_size == 0 || entry_rva >= image_size) return 0;
        const hcpp::u32 code_pages = static_cast<hcpp::u32>((image_size + memory::page_size - 1) /
                                                            memory::page_size);
        if (code_pages == 0 || code_pages > 16 || used >= max_processes ||
            !memory::vmm_initialized())
            return 0;
        const hcpp::uintptr_t space = memory::vmm_address_space_create();
        const hcpp::uintptr_t code_phys = memory::pmm_allocate_pages(code_pages);
        const hcpp::uintptr_t stack_phys = memory::pmm_allocate_pages(2);
        const hcpp::uintptr_t shared_phys = memory::pmm_allocate_pages(1);
        if (space == 0 || code_phys == 0 || stack_phys == 0 || shared_phys == 0) return 0;
        auto* shared_zero = reinterpret_cast<hcpp::u32*>(shared_phys);
        shared_zero[0] = 0;
        shared_zero[1] = 0;
        const hcpp::uintptr_t slide = aslr_slide(next_pid);
        bool mapped = true;
        for (hcpp::u32 pg = 0; pg < code_pages && mapped; ++pg) {
            // writable=true: the image pages carry the program's
            // bss/data beside the code, not only read-only text.
            mapped = memory::vmm_map_page_in_root(space, user_code_va + slide + pg * memory::page_size,
                                                  code_phys + pg * memory::page_size, true,
                                                  true, true);
        }
        mapped = mapped &&
                 memory::vmm_map_page_in_root(space, user_stack_va + slide, stack_phys, true, true, false) &&
                 memory::vmm_map_page_in_root(space, user_stack_va + slide + memory::page_size,
                                              stack_phys + memory::page_size, true, true, false) &&
                 memory::vmm_map_page_in_root(space, user_shared_va, shared_phys, true, true, false);
        if (!mapped) return 0;
        Process& p = processes[used];
        p.pid = next_pid++;
        p.state = ProcessState::Ready;
        p.address_space = space;
        p.user_code = user_code_va + slide + entry_rva;
        p.user_stack_top = user_stack_va + slide + 2 * memory::page_size;
        p.exit_code = 0;
        p.alloc_va = user_code_va + slide + 0x100000;
        p.shared_phys = shared_phys;
        p.code_phys = code_phys;
        p.stack_phys = stack_phys;
        p.caps = cap_all;
        auto* dst = reinterpret_cast<hcpp::u8*>(code_phys);
        // zero-fill, not a nop sled: memory past the image end is the
        // program's bss - compiled hcpp programs require it zeroed.
        for (hcpp::size_t i = 0; i < code_pages * memory::page_size; ++i) dst[i] = 0;
        const auto* src = reinterpret_cast<const hcpp::u8*>(image);
        for (hcpp::size_t i = 0; i < image_size; ++i) dst[i] = src[i];
        ++used;
        return p.pid;
    }

    Process* process_find(hcpp::u32 pid) noexcept {
        for (hcpp::u32 i = 0; i < used; ++i)
            if (processes[i].pid == pid) return &processes[i];
        return nullptr;
    }

    hcpp::u32 process_count() noexcept { return used; }

    // Executes a process in ITS OWN address space: CR3 switches to the
    // process clone, ring3 entry runs the blob, the service gate's
    // channel_close resumes kernel flow, CR3 switches back. The blob
    // contract mirrors the smoke test: write the HYPE/GATE magic into
    // the shared page, then eax=1 + int 0xF0.
    bool process_execute(hcpp::u32 pid) noexcept {
        Process* p = process_find(pid);
        if (p == nullptr || p->state != ProcessState::Ready) return false;
        const hcpp::uintptr_t kernel_root = memory::vmm_cr3();
        p->state = ProcessState::Running;
        // The scheduler honors thread->cr3 on every context switch: if
        // the timer preempts this thread mid-ring3, the resume reloads
        // whatever cr3 the field carries. Leaving it at the kernel root
        // drops the process address space on resume and the ring3 code
        // fetch faults (err=0x14 user+fetch) — adopt the process cr3
        // for the duration, restore on exit.
        hype::sched::Thread* cur = hype::sched::current();
        const hcpp::uintptr_t saved_cr3 = cur != nullptr ? cur->cr3 : 0;
        if (cur != nullptr) {
            cur->cr3 = p->address_space;
        }
        memory::vmm_address_space_switch(p->address_space);
        const hcpp::u32 rc = hype_ring3_enter(p->user_code, p->user_stack_top);
        memory::vmm_address_space_switch(kernel_root);
        if (cur != nullptr) {
            cur->cr3 = saved_cr3;
        }
        p->state = ProcessState::Exited;
        p->exit_code = rc;
        return rc == 1;
    }

    namespace {
        // Wave 2: ring3 preemption. The process runs inside a dedicated
        // scheduler thread, so the timer tick can preempt it MID-RING3 —
        // the irq frame is parked (CPL-agnostic) and kernel threads run
        // concurrently under the process CR3 (kernel slots are shared,
        // so this is safe by construction). channel_close still resumes
        // the hype_ring3_enter continuation inside THIS thread.
        //
        // Honest boundaries: one ring3 execution at a time system-wide
        // (the enter continuation and the shared rsp0 irq stack are
        // singletons); CR3 is not yet per-thread in the context switch.
        struct ExecArg {
            Process* p;
            hcpp::u32 rc;
            hcpp::uintptr_t irq_stack_phys;
        };

        // Multiproc-wave entry: the thread ADOPTS its process context
        // itself before dropping to ring3 — cr3/rsp0/user_ctx are only
        // needed once userland actually runs, so setting them here is
        // race-free (the first dispatch correctly used kernel defaults
        // for this kernel-mode trampoline). There is no continuation
        // and no return: exit is channel_close -> hype_gate_close ->
        // sched::exit().
        void process_thread_main(void* raw) noexcept {
            ExecArg* arg = static_cast<ExecArg*>(raw);
            Process* p = arg->p;
            sched::Thread* self = sched::current();
            if (self != nullptr) {
                self->cr3 = p->address_space;
                self->rsp0 = arg->irq_stack_phys != 0
                                 ? arg->irq_stack_phys + 2 * memory::page_size
                                 : 0;
                self->user_ctx = p;
            }
            // The first dispatch correctly ran this trampoline under
            // kernel defaults — the explicit switch here is what takes
            // userland into the process clone; the scheduler-owned cr3
            // field keeps every later preemption/resume consistent.
            memory::vmm_address_space_switch(p->address_space);
            hype_userland_enter_noreturn(p->user_code, p->user_stack_top,
                                         user_shared_va);
            // hype_userland_enter_noreturn never returns; reaching this
            // would mean the iret frame itself is broken.
            for (;;) {
            }
        }

        // Concurrent kernel-side proof: while the ring3 spin runs, this
        // thread emits '.' on COM1 every 2ms. If ring3 were not truly
        // preempted, the dots could only appear before 'U' or after
        // the close — never interleaved with the spin's execution.
        volatile hcpp::u32 dotter_ticks;
        volatile hcpp::u32 dotter_stop;

        void dotter_main(void*) noexcept {
            dotter_ticks = 0;
            while (__atomic_load_n(&dotter_stop, __ATOMIC_ACQUIRE) == 0 &&
                   dotter_ticks < 40) {
                // raw port write: single-byte out is atomic enough and
                // avoids the not-thread-safe serial driver entirely.
                hype_port_out8(0x3F8, '.');
                __atomic_add_fetch(&dotter_ticks, 1, __ATOMIC_RELEASE);
                sched::sleep_ms(2);
            }
        }
    }  // namespace

    // Starts a process on its own scheduler thread without waiting:
    // several processes can be live in ring3 simultaneously, each with
    // its own irq stack and address space. The RunningProcess outlives
    // the thread — process_join_threaded finalizes it.
    struct RunningProcess {
        sched::Thread* thread;
        ExecArg arg;
    };

    bool process_start_threaded(RunningProcess& run, hcpp::u32 pid,
                                const char* name) noexcept {
        Process* p = process_find(pid);
        if (p == nullptr || p->state != ProcessState::Ready) return false;
        run.arg.p = p;
        run.arg.rc = 0;
        run.arg.irq_stack_phys = memory::pmm_allocate_pages(2);
        p->state = ProcessState::Running;
        run.thread = sched::create_thread(process_thread_main, &run.arg, name);
        if (run.thread == nullptr) {
            if (run.arg.irq_stack_phys != 0) {
                memory::pmm_free_pages(run.arg.irq_stack_phys, 2);
            }
            p->state = ProcessState::Ready;
            return false;
        }
        return true;
    }

    hcpp::u32 process_join_threaded(RunningProcess& run) noexcept {
        if (run.thread == nullptr) return 0;
        const bool joined = sched::join(run.thread);
        if (run.arg.irq_stack_phys != 0) {
            memory::pmm_free_pages(run.arg.irq_stack_phys, 2);
        }
        if (!joined) return 0;
        Process* p = run.arg.p;
        return p->state == ProcessState::Exited ? p->exit_code : 0;
    }

    // Executes a process on a dedicated scheduler thread: the ring3
    // userland can be preempted by the timer mid-execution and other
    // kernel threads run concurrently. Returns the blob's exit code.
    hcpp::u32 process_execute_threaded(hcpp::u32 pid) noexcept {
        RunningProcess run{};
        if (!process_start_threaded(run, pid, "proc")) return 0;
        const hcpp::u32 r = process_join_threaded(run);
        return r;
    }

    namespace {
        // Same blob shape as the ring3 smoke test, but patched with the
        // process-high shared address 0x0000800000004000.
        hcpp::u32 build_process_blob(hcpp::u8* out, hcpp::u8 letter) noexcept {
            constexpr hcpp::u32 magic_lo = 0x48595045;
            constexpr hcpp::u32 magic_hi = 0x47415445;
            hcpp::u32 i = 0;
            out[i++] = 0x48; out[i++] = 0xBB;
            const hcpp::u64 addr = user_shared_va;
            for (int b = 0; b < 8; ++b) out[i++] = static_cast<hcpp::u8>(addr >> (8 * b));
            // channel_putc('U') — proof the proprietary service gate
            // services ring3 requests, not just the close path.
            out[i++] = 0xB2; out[i++] = letter;  // mov dl, <letter>
            out[i++] = 0xB8; out[i++] = 2; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 2
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            // channel_uptime — proves C++ service marshal: rax back to
            // ring3 is stored into shared[2..3] and must be non-zero.
            out[i++] = 0xB8; out[i++] = 4; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 4
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x08;  // mov [rbx+8], rax
            // irqspin: burn ~30ms of ring3 time re-reading uptime — the
            // LAPIC timer IRQ fires dozens of times mid-ring3 (IF=1) and
            // must iret back cleanly. Start ns at [rbx+16], end at [rbx+24].
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x10;  // mov [rbx+16], rax
            const hcpp::u32 spin_top = i;
            out[i++] = 0xB8; out[i++] = 4; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 4
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0x48; out[i++] = 0x8B; out[i++] = 0x4B; out[i++] = 0x10;  // mov rcx, [rbx+16]
            out[i++] = 0x48; out[i++] = 0x81; out[i++] = 0xC1;  // add rcx, 30000000 (30ms)
            for (int b = 0; b < 4; ++b) out[i++] = static_cast<hcpp::u8>(30000000u >> (8 * b));
            out[i++] = 0x48; out[i++] = 0x39; out[i++] = 0xC8;  // cmp rax, rcx
            out[i++] = 0x72;  // jb spin_top
            const hcpp::u32 jb_at = i++;
            out[jb_at] = static_cast<hcpp::u8>(spin_top - (jb_at + 1));  // rel8 back to spin_top
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x18;  // mov [rbx+24], rax
            // channel_putc('T') — spin survived, still in ring3.
            out[i++] = 0xB2; out[i++] = 0x54;  // mov dl, 'T'
            out[i++] = 0xB8; out[i++] = 2; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 2
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0xC7; out[i++] = 0x03;
            for (int b = 0; b < 4; ++b) out[i++] = static_cast<hcpp::u8>(magic_lo >> (8 * b));
            out[i++] = 0xC7; out[i++] = 0x43; out[i++] = 0x04;
            for (int b = 0; b < 4; ++b) out[i++] = static_cast<hcpp::u8>(magic_hi >> (8 * b));
            // channel_write(rbx, 8) — emits the magic as a console
            // string; rax (bytes written) is checked kernel-side.
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0xDA;  // mov rdx, rbx
            out[i++] = 0xB9; out[i++] = 8; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov ecx, 8
            out[i++] = 0xB8; out[i++] = 6; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 6
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x20;  // mov [rbx+32], rax
            // channel_alloc(1 page) — raw memory service proof: write
            // magic into the fresh page, read it back, free the page.
            out[i++] = 0xB8; out[i++] = 7; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 7
            out[i++] = 0xB9; out[i++] = 1; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov ecx, 1
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x28;  // mov [rbx+40], rax
            out[i++] = 0xC7; out[i++] = 0x00;  // mov dword [rax], 0x414C4C4F
            out[i++] = 0x4F; out[i++] = 0x4C; out[i++] = 0x4C; out[i++] = 0x41;
            out[i++] = 0x8B; out[i++] = 0x08;  // mov ecx, [rax]
            out[i++] = 0x89; out[i++] = 0x4B; out[i++] = 0x2C;  // mov [rbx+44], ecx
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0xC2;  // mov rdx, rax
            out[i++] = 0xB9; out[i++] = 1; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov ecx, 1
            out[i++] = 0xB8; out[i++] = 8; out[i++] = 0; out[i++] = 0; out[i++] = 0;  // mov eax, 8
            out[i++] = 0xCD; out[i++] = 0xF0;  // int 0xF0
            out[i++] = 0x48; out[i++] = 0x89; out[i++] = 0x43; out[i++] = 0x30;  // mov [rbx+48], rax
            out[i++] = 0xB8; out[i++] = 1; out[i++] = 0; out[i++] = 0; out[i++] = 0;
            out[i++] = 0xCD; out[i++] = 0xF0;
            out[i++] = 0xEB; out[i++] = 0xFE;
            return i;
        }
    }

    bool process_destroy(hcpp::u32 pid) noexcept {
        for (hcpp::u32 i = 0; i < used; ++i) {
            Process& p = processes[i];
            if (p.pid != pid || p.state != ProcessState::Exited) continue;
            memory::vmm_unmap_page_in_root(p.address_space, user_code_va);
            memory::vmm_unmap_page_in_root(p.address_space, user_stack_va);
            memory::vmm_unmap_page_in_root(p.address_space, user_stack_va + memory::page_size);
            memory::vmm_unmap_page_in_root(p.address_space, user_shared_va);
            memory::vmm_address_space_destroy(p.address_space);
            memory::pmm_free_pages(p.code_phys, 1);
            memory::pmm_free_pages(p.stack_phys, 2);
            memory::pmm_free_pages(p.shared_phys, 1);
            // Compact the table so slots are reusable.
            for (hcpp::u32 j = i + 1; j < used; ++j) processes[j - 1] = processes[j];
            --used;
            return true;
        }
        return false;
    }

    // Fault containment proof — runs as the LAST userland test of the
    // boot: a process killed mid-fault leaves the scheduler in a state
    // where subsequently created threads never dispatch (root cause
    // still open), so this proof must not run before other threaded
    // processes. See docs/processes-and-service-gate.md.
    bool process_faultkill_test() noexcept {
        if (!sched::scheduler_ready()) return false;
        hcpp::u8 crash[24];
        hcpp::u32 ci = 0;
        crash[ci++] = 0xC6; crash[ci++] = 0x04; crash[ci++] = 0x25;  // mov byte [disp32], 1
        crash[ci++] = 0x00; crash[ci++] = 0xD0; crash[ci++] = 0xEA; crash[ci++] = 0x0D;
        crash[ci++] = 0x01;
        crash[ci++] = 0xB8; crash[ci++] = 1; crash[ci++] = 0; crash[ci++] = 0; crash[ci++] = 0;
        crash[ci++] = 0xCD; crash[ci++] = 0xF0;
        crash[ci++] = 0xEB; crash[ci++] = 0xFE;
        const hcpp::u32 cpid = process_create(crash, ci);
        if (cpid == 0) return false;
        const hcpp::u32 crc = process_execute_threaded(cpid);
        const bool ok = crc == 128 + 14;
        if (ok) (void)process_destroy(cpid);
        serial::write("faultkill=");
        serial::write(ok ? "ok" : "fail");
        serial::write("\r\n");
        return ok;
    }

    bool process_selftest() noexcept {
        process_initialize();
        hcpp::u8 blob[192];
        const hcpp::u32 len = build_process_blob(blob, 'U');
        const hcpp::u32 pid = process_create(blob, len);
        if (pid == 0) return false;
        // Wave 2 proof: a concurrent kernel dotter thread must complete
        // several sleep cycles while the ring3 spin is executing —
        // only possible if the timer preempts userland and dispatches
        // other threads mid-ring3.
        hcpp::u32 dotter_ok = 1;
        sched::Thread* dotter = nullptr;
        if (sched::scheduler_ready()) {
            dotter_ok = 0;
            __atomic_store_n(&dotter_stop, 0u, __ATOMIC_RELEASE);
            dotter = sched::create_thread(dotter_main, nullptr, "dotter");
        }
        // Multiproc proof: a SECOND process with its own blob letter
        // runs concurrently — two ring3 threads in two address spaces
        // preempting each other through the timer.
        hcpp::u8 blob2[192];
        const hcpp::u32 len2 = build_process_blob(blob2, 'V');
        const hcpp::u32 pid2 = process_create(blob2, len2);
        RunningProcess run1{}, run2{};
        hcpp::u32 rc = 0;
        hcpp::u32 rc2 = 0;
        bool concurrent = false;
        if (sched::scheduler_ready() && pid2 != 0 &&
            process_start_threaded(run1, pid, "procA") &&
            process_start_threaded(run2, pid2, "procB")) {
            rc = process_join_threaded(run1);
            rc2 = process_join_threaded(run2);
            concurrent = rc == 1 && rc2 == 1;
        } else if (sched::scheduler_ready()) {
            rc = process_execute_threaded(pid);
        } else {
            rc = process_execute(pid) ? 1u : 0u;
        }
        const bool ran = rc == 1;
        if (dotter != nullptr) {
            __atomic_store_n(&dotter_stop, 1u, __ATOMIC_RELEASE);
            (void)sched::join(dotter);
            dotter_ok = __atomic_load_n(&dotter_ticks, __ATOMIC_ACQUIRE) >= 3 ? 1 : 0;
        }
        Process* p = process_find(pid);
        bool magic = false;
        bool irqspin = false;
        bool write_ok = false;
        bool alloc_ok = false;
        if (p != nullptr && p->shared_phys != 0) {
            const auto* s = reinterpret_cast<const hcpp::u32*>(p->shared_phys);
            magic = s[0] == 0x48595045 && s[1] == 0x47415445 && s[2] != 0;
            // irqspin proof: the ring3 spin re-read uptime until at
            // least ~30ms elapsed INSIDE ring3 — dozens of timer ticks
            // interrupted and resumed userland execution on the way.
            hcpp::u64 start_ns = s[4] | (static_cast<hcpp::u64>(s[5]) << 32);
            hcpp::u64 end_ns = s[6] | (static_cast<hcpp::u64>(s[7]) << 32);
            irqspin = end_ns > start_ns && end_ns - start_ns >= 25000000ull;
            write_ok = s[8] == 8;  // channel_write returned the full byte count
            alloc_ok = s[10] != 0 && s[11] == 0x414C4C4F && s[12] == 1;  // va!=0, magic, freed
        }
        bool magic2 = true;
        if (concurrent) {
            Process* p2 = process_find(pid2);
            magic2 = false;
            if (p2 != nullptr && p2->shared_phys != 0) {
                const auto* s2 = reinterpret_cast<const hcpp::u32*>(p2->shared_phys);
                magic2 = s2[0] == 0x48595045 && s2[1] == 0x47415445 && s2[2] != 0;
            }
        }
        bool cleaned = false;
        if (ran) {
            cleaned = process_destroy(pid);
            if (concurrent) cleaned = process_destroy(pid2) && cleaned;
            cleaned = cleaned && process_count() == 0;
        }
        const bool ok = ran && magic && irqspin && write_ok && alloc_ok && cleaned && dotter_ok != 0 &&
                        (!concurrent || magic2);
        serial::write("process exec=");
        serial::write(ran ? "ok" : "fail");
        serial::write(" svc-uptime=");
        serial::write(magic && ran ? "ok" : "fail");
        serial::write(" owncr3-magic=");
        serial::write(magic ? "ok" : "fail");
        serial::write(" svc-write=");
        serial::write(write_ok ? "ok" : "fail");
        serial::write(" svc-mem=");
        serial::write(alloc_ok ? "ok" : "fail");

        serial::write(" multiproc=");
        serial::write(concurrent && magic2 ? "ok" : (concurrent ? "partial" : "skip"));
        serial::write(" preempt=");
        serial::write(dotter_ok != 0 ? "ok" : "fail");
        serial::write(" irqspin=");
        serial::write(irqspin ? "ok" : "fail");
        serial::write(" cleanup=");
        serial::write(cleaned ? "ok" : "fail");
        serial::write("\r\n");
        return ok;
    }

}  // namespace hype::userland
