#pragma once
#include "../ui/canvas.h"

namespace hype::oobe::bg {

    // procedural red circuit-board backdrop — asm-accelerated spans,
    // deterministic layout, pulses animated by anim_tick
    void paint_circuit(ui::Canvas& canvas, const ui::Rect& screen,
                       hcpp::u32 anim_tick) noexcept;

}  // namespace hype::oobe::bg
