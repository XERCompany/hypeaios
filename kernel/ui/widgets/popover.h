#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn popover — anchored floating panel: rounded border, shadow
    // hint, arrow nub toward the anchor side
    class Popover : public Widget {
    public:
        Popover() noexcept = default;

        void set_open(bool open) noexcept;
        bool open() const noexcept;
        void set_anchor_below(bool below) noexcept;  // arrow up or down

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        bool open_ = false;
        bool below_ = true;
    };

}  // namespace hype::ui
