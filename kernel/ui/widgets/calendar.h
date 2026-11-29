#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn calendar — month grid: weekday header, day cells, nav arrows;
    // selected day accent-filled, today ringed
    class Calendar : public Widget {
    public:
        Calendar() noexcept = default;

        void set_month(hcpp::u32 year, hcpp::u32 month) noexcept;  // month 1-12
        void set_selected(hcpp::u32 day) noexcept;
        hcpp::u32 selected() const noexcept;
        hcpp::u32 year() const noexcept;
        hcpp::u32 month() const noexcept;
        void prev_month() noexcept;
        void next_month() noexcept;
        // day cell index at a click position inside bounds, 0 = none
        hcpp::u32 day_at(hcpp::i32 x, hcpp::i32 y) const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        hcpp::u32 year_ = 2026;
        hcpp::u32 month_ = 1;
        hcpp::u32 selected_ = 0;
        static hcpp::u32 days_in(hcpp::u32 year, hcpp::u32 month) noexcept;
        static hcpp::u32 first_weekday(hcpp::u32 year, hcpp::u32 month) noexcept;
    };

}  // namespace hype::ui
