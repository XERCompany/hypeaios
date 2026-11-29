#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn carousel — horizontal item strip: one active child at a
    // time, prev/next chevrons at the edges, index dots underneath
    class Carousel : public Widget {
    public:
        Carousel() noexcept = default;

        bool add_slide(Widget* slide) noexcept;
        void set_index(hcpp::u32 index) noexcept;
        hcpp::u32 index() const noexcept;
        hcpp::u32 count() const noexcept;
        void next() noexcept;
        void prev() noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        hcpp::u32 index_ = 0;
    };

}  // namespace hype::ui
