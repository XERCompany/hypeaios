#pragma once

// Userland heap over the channel memory services (alloc/free pages).
//
// Pages come from the kernel in chunks of up to 16 pages (64 KiB);
// allocations are 16-byte aligned and served from a free list with
// forward coalescing. Compact first-generation allocator: correctness
// first, no libc anywhere in the picture.

#include "../types.hpp"
#include "channel.hpp"

namespace hcpp::userland {

    namespace detail {
        constexpr u64 page_size = 4096;
        constexpr u32 chunk_pages = 16;
        constexpr u64 alignment = 16;

        struct block {
            size_t size;  // payload bytes, excluding header
            bool free;
            block* next;
        };
    }  // namespace detail

    inline detail::block*& heap_head() {
        static detail::block* head = nullptr;
        return head;
    }

    inline bool heap_grow() {
        void* memory = alloc_pages(detail::chunk_pages);
        if (memory == nullptr) return false;
        auto* fresh = static_cast<detail::block*>(memory);
        fresh->size = detail::chunk_pages * detail::page_size -
                      sizeof(detail::block);
        fresh->free = true;
        fresh->next = nullptr;

        detail::block** tail = &heap_head();
        while (*tail != nullptr) tail = &(*tail)->next;
        *tail = fresh;
        return true;
    }

    inline void* allocate(size_t size) {
        if (size == 0) return nullptr;
        size = (size + detail::alignment - 1) & ~(detail::alignment - 1);

        for (int attempt = 0; attempt < 2; ++attempt) {
            for (detail::block* b = heap_head(); b != nullptr; b = b->next) {
                if (!b->free || b->size < size) continue;
                if (b->size >= size + sizeof(detail::block) +
                                       detail::alignment) {
                    auto* rest = reinterpret_cast<detail::block*>(
                        reinterpret_cast<u8*>(b + 1) + size);
                    rest->size = b->size - size - sizeof(detail::block);
                    rest->free = true;
                    rest->next = b->next;
                    b->next = rest;
                    b->size = size;
                }
                b->free = false;
                return static_cast<void*>(b + 1);
            }
            if (!heap_grow()) return nullptr;
        }
        return nullptr;
    }

    inline void release(void* pointer) {
        if (pointer == nullptr) return;
        auto* b = static_cast<detail::block*>(pointer) - 1;
        b->free = true;
        for (detail::block* it = heap_head(); it != nullptr; it = it->next) {
            if (it->free && it->next != nullptr && it->next->free &&
                reinterpret_cast<u8*>(it + 1) + it->size ==
                    reinterpret_cast<u8*>(it->next)) {
                it->size += sizeof(detail::block) + it->next->size;
                it->next = it->next->next;
            }
        }
    }

}  // namespace hcpp::userland
