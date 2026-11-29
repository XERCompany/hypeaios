#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn navigation-menu — horizontal top-level menu: items with
    // chevrons, hover/active underline wash, dropdown panel hook
    class NavigationMenu : public Widget {
    public:
        static constexpr hcpp::size_t max_items = 6;

        NavigationMenu() noexcept = default;

        bool add_item(hcpp::StringView label) noexcept;
        hcpp::size_t item_count() const noexcept;
        void set_active(hcpp::u32 index) noexcept;
        hcpp::u32 active() const noexcept;
        hcpp::i32 item_at(hcpp::i32 x) const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char items_[max_items][20] = {};
        hcpp::size_t count_ = 0;
        hcpp::u32 active_ = 0;
    };

}  // namespace hype::ui
