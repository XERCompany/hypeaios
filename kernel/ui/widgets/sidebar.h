#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn sidebar — app navigation rail: grouped sections, item rows
    // with active accent wash, collapsed width variant
    class Sidebar : public Widget {
    public:
        static constexpr hcpp::size_t max_items = 12;
        static constexpr hcpp::size_t max_groups = 4;

        Sidebar() noexcept = default;

        bool add_group(hcpp::StringView label) noexcept;
        bool add_item(hcpp::StringView label) noexcept;  // into last group
        void set_active(hcpp::u32 index) noexcept;
        hcpp::u32 active() const noexcept;
        void set_collapsed(bool collapsed) noexcept;
        bool collapsed() const noexcept;
        // item index at click position, -1 none
        hcpp::i32 item_at(hcpp::i32 y) const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char groups_[max_groups][20] = {};
        char items_[max_items][24] = {};
        hcpp::u8 item_group_[max_items] = {};
        hcpp::size_t group_count_ = 0;
        hcpp::size_t item_count_ = 0;
        hcpp::u32 active_ = 0;
        bool collapsed_ = false;
    };

}  // namespace hype::ui
