#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn hover-card — lightweight preview panel shown after a hover
    // delay: title + body lines, rounded border, subtle shadow
    class HoverCard : public Widget {
    public:
        HoverCard() noexcept = default;

        void set_title(hcpp::StringView title) noexcept;
        void set_body(hcpp::StringView body) noexcept;
        void set_open(bool open) noexcept;
        bool open() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char title_[40] = {};
        char body_[96] = {};
        bool open_ = false;
    };

}  // namespace hype::ui
