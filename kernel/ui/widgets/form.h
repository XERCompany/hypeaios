#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn form — field container: label row, control slot, description
    // and error message lines; invalid state turns accents destructive-red
    class Form : public Widget {
    public:
        Form() noexcept = default;

        void set_label(hcpp::StringView label) noexcept;
        void set_description(hcpp::StringView description) noexcept;
        void set_error(hcpp::StringView error) noexcept;  // empty = valid
        bool invalid() const noexcept;
        void set_control(Widget* control) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char label_[32] = {};
        char description_[64] = {};
        char error_[64] = {};
        Widget* control_ = nullptr;
    };

}  // namespace hype::ui
