#pragma once

#include "hcpp/types.hpp"

namespace hype::userland {

    // HXER — proprietary HypeAI userland executable format (NOT ELF):
    //   [0..3]   magic "HXER1"
    //   [4..7]   entry rva (u32, from file start)
    //   [8..11]  image size (u32, whole file)
    //   [12..15] flags (reserved, must be 0)
    // The image is loaded contiguously at the process user code base;
    // execution starts at base+entry_rva with rbx = shared page VA.
    constexpr hcpp::u32 hxeru_magic = 0x52455848;  // "HXER1" little-endian

    struct HxeruInfo {
        hcpp::u32 entry_rva;
        hcpp::u32 image_size;
        bool valid;
    };

    HxeruInfo hxeru_probe(const void* image, hcpp::u32 size) noexcept;
    // Creates a process from an HXER image (multi-page user mapping).
    hcpp::u32 process_create_hxeru(const void* image, hcpp::u32 size) noexcept;
    bool hxeru_selftest() noexcept;

}  // namespace hype::userland
