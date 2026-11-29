#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn resizable — split pane: two children with a draggable
    // gutter between them; ratio in per-mille of the leading pane
    class Resizable : public Widget {
    public:
        Resizable() noexcept = default;

        void set_panes(Widget* leading, Widget* trailing) noexcept;
        void set_ratio(hcpp::u32 per_mille) noexcept;  // 0..1000
        hcpp::u32 ratio() const noexcept;
        // gutter rect for drag hit-testing
        Rect gutter_rect() const noexcept;
        void drag_to(hcpp::i32 x) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        Widget* leading_ = nullptr;
        Widget* trailing_ = nullptr;
        hcpp::u32 ratio_ = 500;
    };

}  // namespace hype::ui
