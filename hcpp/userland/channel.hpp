#pragma once

// HypeAICode++ userland channel surface.
//
// Ring3 programs (.hxer) talk to the kernel exclusively through the
// proprietary service gate (int 0xF0) - HypeAI OS has no syscalls by
// design. This header is the typed hcpp face of the channel ABI; it
// includes nothing beyond the hcpp core types.

#include "../types.hpp"

namespace hcpp::userland {

    enum class channel_op : u32 {
        close = 1,   // terminate the calling process
        putc = 2,    // dl = character
        getc = 3,    // rax = input character (0 if none)
        uptime = 4,  // rax = nanoseconds since boot
        random = 5,  // rax = random byte
        write = 6,   // rdx = ptr, rcx = len (<= 240)
        alloc = 7,   // ecx = pages (<= 16), rax = user VA or 0
        free = 8,    // rdx = va, ecx = pages, rax = pages freed
    };

    inline u64 gate(channel_op op, u64 arg1, u64 arg2) {
        u64 result;
        asm volatile("int $0xF0"
                     : "=a"(result)
                     : "a"(static_cast<u32>(op)), "d"(arg1), "c"(arg2)
                     : "memory");
        return result;
    }

    [[noreturn]] inline void exit() {
        gate(channel_op::close, 0, 0);
        for (;;) {
        }
    }

    inline void putc(char c) { gate(channel_op::putc, static_cast<u8>(c), 0); }

    inline u8 getc() { return static_cast<u8>(gate(channel_op::getc, 0, 0)); }

    inline u64 uptime_ns() { return gate(channel_op::uptime, 0, 0); }

    inline u8 random_byte() {
        return static_cast<u8>(gate(channel_op::random, 0, 0));
    }

    inline size_t write(const void* data, size_t size) {
        return static_cast<size_t>(gate(
            channel_op::write, reinterpret_cast<uintptr_t>(data), size));
    }

    inline void* alloc_pages(u32 pages) {
        return reinterpret_cast<void*>(gate(channel_op::alloc, 0, pages));
    }

    inline u32 free_pages(void* address, u32 pages) {
        return static_cast<u32>(gate(
            channel_op::free, reinterpret_cast<uintptr_t>(address), pages));
    }

}  // namespace hcpp::userland
