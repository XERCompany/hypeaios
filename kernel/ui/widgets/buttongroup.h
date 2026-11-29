#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn button-group — buttons joined into one control: shared
    // border, no radius at the joints, single-pixel separators
    class ButtonGroup : public Widget {
    public:
        ButtonGroup() noexcept = default;

        bool add_button(Widget* button) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
    };

}  // namespace hype::ui
