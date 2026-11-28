#!/usr/bin/env python3
"""Emit kernel/userland/<name>.cc from a flat HXER binary."""
import struct
import sys

binary, out, name = sys.argv[1], sys.argv[2], sys.argv[3]
data = bytearray(open(binary, "rb").read())
struct.pack_into("<I", data, 8, len(data))
lines = []
for i in range(0, len(data), 12):
    lines.append("    " + ", ".join("0x%02X" % b for b in data[i:i + 12]) + ",")
header = f"""// Embedded HXER userland C++ program - generated from
// kernel/userland/programs/{name}.cc (hcpp userland, clang++ freestanding)
// linked flat via hxercpp_shim.asm + hxercpp_link.ld by
// tools/build_hxer_program.sh. Regenerate and re-paste when the
// program changes, same embedding contract as hxerhello.

#include "kernel/userland/{name}.h"

namespace hype::userland {{
    const hcpp::u8 {name}_image[] = {{
"""
footer = f"""
    }};
    const hcpp::u32 {name}_image_size = sizeof({name}_image);
}}  // namespace hype::userland
"""
open(out, "w").write(header + "\n".join(lines) + footer)
