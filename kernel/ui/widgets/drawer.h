#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn drawer — bottom sheet with a drag pill at the top;
    // sibling of Sheet specialized to the bottom edge, rounded top
    class Drawer : public Widget {
    public:
        Drawer() noexcept = default;

        void set_open(bool open) noexcept;
        bool open() const noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        bool open_ = false;
    };

}  // namespace hype::ui
