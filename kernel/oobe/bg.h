#pragma once
#include "../ui/canvas.h"

namespace hype::oobe::bg {

    // procedural red circuit-board backdrop — asm-accelerated spans,
    // deterministic layout, pulses animated by anim_tick
    void paint_circuit(ui::Canvas& canvas, const ui::Rect& screen,
                       hcpp::u32 anim_tick) noexcept;

    // re-blit the cached board over the full screen — for repaint-driven
    // consumers (greeter) that draw volatile content on top and need a
    // clean board again each pass. Cheap: straight rows from the cache.
    void blit_cache(ui::Canvas& canvas, const ui::Rect& screen) noexcept;
    void bg_invalidate() noexcept;

}  // namespace hype::oobe::bg
