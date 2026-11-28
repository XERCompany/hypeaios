#!/usr/bin/env python3
"""Emit kernel/userland/hxercpp.cc from a flat HXER binary."""
import struct
import sys

data = bytearray(open(sys.argv[1], "rb").read())
struct.pack_into("<I", data, 8, len(data))
lines = []
for i in range(0, len(data), 12):
    lines.append("    " + ", ".join("0x%02X" % b for b in data[i:i + 12]) + ",")
header = """// Embedded HXER userland C++ program - generated from
// kernel/userland/programs/hxercpp.cc (hcpp userland, clang++ freestanding)
// linked flat via hxercpp_shim.asm + hxercpp_link.ld by
// tools/build_hxercpp.sh. Regenerate and re-paste when the program
// changes, same embedding contract as hxerhello.

#include "kernel/userland/hxercpp.h"

namespace hype::userland {
    const hcpp::u8 hxercpp_image[] = {
"""
footer = """
    };
    const hcpp::u32 hxercpp_image_size = sizeof(hxercpp_image);
}  // namespace hype::userland
"""
open(sys.argv[2], "w").write(header + "\n".join(lines) + footer)
