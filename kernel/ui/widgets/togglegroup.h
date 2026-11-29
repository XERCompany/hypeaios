#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn toggle-group — joined row of press-state items; single mode
    // acts like a radio row, multi mode latches each independently
    class ToggleGroup : public Widget {
    public:
        static constexpr hcpp::size_t max_items = 8;

        ToggleGroup() noexcept = default;

        bool add_item(hcpp::StringView label) noexcept;
        void set_multi(bool multi) noexcept;
        bool multi() const noexcept;
        void press(hcpp::u32 index) noexcept;   // click/key activation
        bool is_on(hcpp::u32 index) const noexcept;
        hcpp::u32 first_on() const noexcept;    // single-mode selection

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char items_[max_items][20] = {};
        bool on_[max_items] = {};
        hcpp::size_t count_ = 0;
        bool multi_ = false;
    };

}  // namespace hype::ui
