#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn aspect-ratio — container enforcing a w/h ratio on its child:
    // measure derives height from the offered width
    class AspectRatio : public Widget {
    public:
        AspectRatio() noexcept = default;
        explicit AspectRatio(hcpp::u32 w, hcpp::u32 h) noexcept;

        void set_ratio(hcpp::u32 w, hcpp::u32 h) noexcept;
        void set_content(Widget* content) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;

    private:
        hcpp::u32 rw_ = 16;
        hcpp::u32 rh_ = 9;
        Widget* content_ = nullptr;
    };

}  // namespace hype::ui
