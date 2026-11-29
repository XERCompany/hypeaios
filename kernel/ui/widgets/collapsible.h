#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn collapsible — a single open/close container; the child is
    // shown only while open, height animates stepwise per repaint tick
    class Collapsible : public Widget {
    public:
        Collapsible() noexcept = default;

        void set_content(Widget* content) noexcept;
        void set_open(bool open) noexcept;
        bool open() const noexcept;
        bool toggle() noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;

    private:
        Widget* content_ = nullptr;
        bool open_ = false;
    };

}  // namespace hype::ui
