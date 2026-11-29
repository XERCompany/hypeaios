#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn card — rounded-xl bordered surface with title/description
    // header and a content area; children land in the content slot
    class Card : public Widget {
    public:
        Card() noexcept = default;

        void set_title(hcpp::StringView title) noexcept;
        void set_description(hcpp::StringView description) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char title_[48] = {};
        char description_[96] = {};
    };

}  // namespace hype::ui
