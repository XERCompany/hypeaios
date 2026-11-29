#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn breadcrumb — horizontal path trail: links separated by /,
    // the last item is the current page (foreground, not a link)
    class Breadcrumb : public Widget {
    public:
        static constexpr hcpp::size_t max_items = 8;

        Breadcrumb() noexcept = default;

        bool add_item(hcpp::StringView label) noexcept;
        hcpp::size_t item_count() const noexcept;
        void clear() noexcept;
        // hit-test row index for a click x, or -1
        hcpp::i32 item_at(hcpp::i32 x) const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char items_[max_items][24] = {};
        hcpp::size_t count_ = 0;
        hcpp::i32 widths_[max_items] = {};
    };

}  // namespace hype::ui
