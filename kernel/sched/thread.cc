#include "kernel/sched/internal.h"

#include "kernel/arch/x86/cpu.h"
#include "kernel/memory/pmm.h"
#include "kernel/memory/vmm.h"
#include "kernel/time/timer.h"

// Thread lifecycle for the HypeAI scheduler (issue #137): creation,
// voluntary yield, timed sleep, exit and join. The actual pick-and-
// switch logic lives in scheduler.cc (schedule_locked); every entry
// point here wraps it in irq_save + rq_lock. PMM stack alloc/free
// runs under alloc_lock in thread context only — never under rq_lock
// and never inside IRQ context — so the timer tick can spin on
// rq_lock without ever needing the PMM.

namespace hype::sched {

    namespace {
        // Initial context must mirror exactly what hype_context_switch's
        // epilogue consumes: a valid FXSAVE image at the 16-aligned cookie,
        // the allocation-base back-pointer at [cookie+512], and 536 bytes
        // above it the GP frame (r15..rbp zeros, then the entry point).
        hcpp::u64 seed_thread_stack(hcpp::uintptr_t base, hcpp::u32 pages,
                                    void (*entry)() noexcept) noexcept {
            const hcpp::u64 top = base + static_cast<hcpp::u64>(pages) * memory::page_size;
            auto* frame = reinterpret_cast<hcpp::u64*>(top - 56);  // 6 regs + entry
            for (int i = 0; i < 6; ++i) frame[i] = 0;
            frame[6] = reinterpret_cast<hcpp::u64>(entry);
            const hcpp::u64 alloc_base = reinterpret_cast<hcpp::u64>(frame) - 536;
            const hcpp::u64 fx = alloc_base & ~static_cast<hcpp::u64>(15);
            auto* fxmem = reinterpret_cast<hcpp::u8*>(fx);
            for (hcpp::u32 i = 0; i < 512; ++i) fxmem[i] = 0;
            fxmem[0] = 0x7F;  // FCW: x87 default control word 0x037F
            fxmem[1] = 0x03;
            fxmem[24] = 0x80;  // MXCSR: SSE default 0x1F80
            fxmem[25] = 0x1F;
            *reinterpret_cast<hcpp::u64*>(fx + 512) = alloc_base;
            return fx;
        }

        void copy_name(char* dst, const char* src) noexcept {
            hcpp::size_t i = 0;
            if (src != nullptr)
                while (src[i] != '\0' && i < 11) {
                    dst[i] = src[i];
                    ++i;
                }
            dst[i] = '\0';
        }

        // High virtual region for guarded NX thread stacks. Each slot is
        // guard page + thread_stack_pages usable pages; the guard stays
        // unmapped so a descending stack overflow faults instead of
        // corrupting the neighbour. Slots are a simple bitmap — max 32.
        constexpr hcpp::u64 stack_region_base = 0x0000004000000000ull;
        constexpr hcpp::u32 pages_per_slot = thread_stack_pages + 1;
        hcpp::u32 stack_slot_bitmap;

        hcpp::uintptr_t slot_va(hcpp::u32 slot) noexcept {
            return static_cast<hcpp::uintptr_t>(stack_region_base +
                                                static_cast<hcpp::u64>(slot) * pages_per_slot * memory::page_size);
        }

        int stack_slot_alloc() noexcept {
            for (hcpp::u32 i = 0; i < max_threads; ++i)
                if ((stack_slot_bitmap & (1u << i)) == 0) {
                    stack_slot_bitmap |= 1u << i;
                    return static_cast<int>(i);
                }
            return -1;
        }

        void stack_slot_free(hcpp::uintptr_t guard_va) noexcept {
            if (guard_va < stack_region_base) return;
            const hcpp::u64 slot =
                (guard_va - stack_region_base) / (static_cast<hcpp::u64>(pages_per_slot) * memory::page_size);
            if (slot < max_threads) stack_slot_bitmap &= ~(1u << slot);
        }

        // Maps `pages` physical frames at guard_va+page_size.. as writable,
        // non-user, non-executable; guard_va itself is left unmapped.
        bool map_guarded_stack(hcpp::uintptr_t guard_va, hcpp::uintptr_t physical,
                               hcpp::u32 pages) noexcept {
            hcpp::u32 mapped = 0;
            for (; mapped < pages; ++mapped) {
                if (!memory::vmm_map_page(guard_va + (mapped + 1) * memory::page_size,
                                          physical + mapped * memory::page_size,
                                          true, false, false))
                    break;
            }
            if (mapped != pages) {
                for (hcpp::u32 i = 0; i < mapped; ++i)
                    memory::vmm_unmap_page(guard_va + (i + 1) * memory::page_size);
                return false;
            }
            return true;
        }

        void unmap_guarded_stack(hcpp::uintptr_t guard_va, hcpp::u32 pages) noexcept {
            for (hcpp::u32 i = 0; i < pages; ++i)
                memory::vmm_unmap_page(guard_va + (i + 1) * memory::page_size);
        }

    }  // namespace

    Thread* create_thread(ThreadFn fn, void* arg, const char* name,
                          hcpp::u8 affinity) noexcept {
        if (!scheduler_ready() || fn == nullptr) return nullptr;

        hcpp::u64 flags = irq_save();
        kernel::spinlock_acquire(rq_lock);
        Thread* t = nullptr;
        for (auto& slot : threads) {
            if (slot.state == static_cast<hcpp::u32>(ThreadState::Free)) {
                slot.state = static_cast<hcpp::u32>(ThreadState::Spawning);
                t = &slot;
                break;
            }
        }
        kernel::spinlock_release(rq_lock);
        irq_restore(flags);
        if (t == nullptr) return nullptr;

        kernel::spinlock_acquire(alloc_lock);
        const hcpp::uintptr_t stack = memory::pmm_allocate_pages(thread_stack_pages);
        hcpp::uintptr_t stack_va = 0;
        hcpp::uintptr_t guard_va = 0;
        if (stack != 0 && memory::vmm_initialized()) {
            const int slot = stack_slot_alloc();
            if (slot >= 0) {
                const hcpp::uintptr_t candidate = slot_va(static_cast<hcpp::u32>(slot));
                if (map_guarded_stack(candidate, stack, thread_stack_pages)) {
                    guard_va = candidate;
                    stack_va = candidate + memory::page_size;  // usable base above the guard
                } else {
                    stack_slot_free(candidate);
                }
            }
        }
        kernel::spinlock_release(alloc_lock);
        if (stack == 0) {
            flags = irq_save();
            kernel::spinlock_acquire(rq_lock);
            t->state = static_cast<hcpp::u32>(ThreadState::Free);
            kernel::spinlock_release(rq_lock);
            irq_restore(flags);
            return nullptr;
        }

        // Fill the reserved slot field by field — a blanket reset would
        // momentarily drop state back to Free and let a racing
        // create_thread() on another CPU double-book the slot.
        t->rsp = 0;
        t->entry = fn;
        t->arg = arg;
        t->stack_base = stack;
        t->stack_va = stack_va;
        t->stack_guard_va = guard_va;
        t->stack_pages = thread_stack_pages;
        t->affinity = affinity;
        t->is_idle = 0;
        t->reserved = 0;
        t->running_cpu = cpu_none;
        t->wake_at_ns = 0;
        t->ticks = 0;
        // Slots are recycled: a slot previously owned by a ring3-carrying
        // process thread still holds its cr3/rsp0/user_ctx. Without an
        // explicit reset a fresh kernel thread inherits the dead process
        // address space root — the scheduler then switches CR3 to a page
        // that process_destroy already returned to the PMM, the very next
        // instruction fetch misses every kernel mapping, and the machine
        // triple-faults with no serial output (the silent post-boot
        // reboot). Kernel threads must start with clean ring3 state.
        t->rsp0 = 0;
        t->cr3 = 0;
        t->user_ctx = nullptr;
        copy_name(t->name, name);
        const hcpp::uintptr_t usable_base = stack_va != 0 ? stack_va : stack;
        t->rsp = seed_thread_stack(usable_base, thread_stack_pages, thread_entry);

        flags = irq_save();
        kernel::spinlock_acquire(rq_lock);
        static hcpp::u32 next_id = 1000;
        t->id = next_id++;
        t->state = static_cast<hcpp::u32>(ThreadState::Ready);
        (void)enqueue_locked(t);
        kernel::spinlock_release(rq_lock);
        irq_restore(flags);
        return t;
    }

    void yield() noexcept {
        if (!scheduler_ready()) return;
        const hcpp::u64 flags = irq_save();
        kernel::spinlock_acquire(rq_lock);
        schedule_locked(this_cpu());
        kernel::spinlock_release(rq_lock);
        irq_restore(flags);
    }

    void sleep_ms(hcpp::u64 ms) noexcept {
        Thread* self = current();
        if (!scheduler_ready() || self == nullptr) return;
        const hcpp::u64 flags = irq_save();
        kernel::spinlock_acquire(rq_lock);
        self->wake_at_ns = time::uptime_ns() + ms * 1000000ull;
        self->state = static_cast<hcpp::u32>(ThreadState::Sleeping);
        schedule_locked(this_cpu());
        kernel::spinlock_release(rq_lock);
        irq_restore(flags);
    }

    void exit() noexcept {
        Thread* self = current();
        if (self != nullptr && scheduler_ready()) {
            const hcpp::u64 flags = irq_save();
            kernel::spinlock_acquire(rq_lock);
            self->state = static_cast<hcpp::u32>(ThreadState::Dead);
            schedule_locked(this_cpu());
            // Unreachable once a switch happened — the resumed thread
            // unwinds through its own epilogue instead. If nothing else
            // could run (no idle), the dead thread falls out here and
            // parks as a last-resort halt loop.
            kernel::spinlock_release(rq_lock);
            irq_restore(flags);
        }
        for (;;) hype_cpu_halt();
    }

    bool join(Thread* t) noexcept {
        if (t == nullptr) return false;
        const hcpp::u64 deadline = time::uptime_ns() + 5000ull * 1000000ull;
        while (t->state != static_cast<hcpp::u32>(ThreadState::Dead)) {
            if (t->state == static_cast<hcpp::u32>(ThreadState::Free) ||
                time::uptime_ns() > deadline)
                return false;
            yield();
        }
        if (t->stack_base != 0) {
            kernel::spinlock_acquire(alloc_lock);
            if (t->stack_guard_va != 0) {
                unmap_guarded_stack(t->stack_guard_va, t->stack_pages);
                stack_slot_free(t->stack_guard_va);
            }
            (void)memory::pmm_free_pages(t->stack_base, t->stack_pages);
            kernel::spinlock_release(alloc_lock);
            t->stack_base = 0;
            t->stack_va = 0;
            t->stack_guard_va = 0;
        }
        const hcpp::u64 flags = irq_save();
        kernel::spinlock_acquire(rq_lock);
        t->state = static_cast<hcpp::u32>(ThreadState::Free);
        kernel::spinlock_release(rq_lock);
        irq_restore(flags);
        return true;
    }

    // Validates the guarded-stack mechanism end to end without spawning a
    // thread: guard unmapped, usable page live at the same physical frame,
    // write/read through the high virtual alias, clean teardown.
    bool stack_guard_selftest() noexcept {
        if (!memory::vmm_initialized()) return false;
        constexpr hcpp::uintptr_t guard = 0x0000005000000000ull;
        const hcpp::uintptr_t phys = memory::pmm_allocate_pages(1);
        if (phys == 0) return false;
        if (!map_guarded_stack(guard, phys, 1)) {
            memory::pmm_free_pages(phys, 1);
            return false;
        }
        const bool guard_unmapped = memory::vmm_translate(guard) == 0;
        const hcpp::uintptr_t usable = guard + memory::page_size;
        auto* value = reinterpret_cast<volatile hcpp::u64*>(usable);
        *value = 0x4755415244313233ull;
        const bool rw_ok = *value == 0x4755415244313233ull &&
                           memory::vmm_translate(usable) == phys;
        unmap_guarded_stack(guard, 1);
        const bool freed = memory::pmm_free_pages(phys, 1);
        return guard_unmapped && rw_ok && freed && memory::vmm_translate(usable) == 0;
    }

}  // namespace hype::sched
