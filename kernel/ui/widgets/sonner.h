#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn sonner — stacked toast notifications bottom-right: title +
    // description, auto-expire by tick count, newest on top
    class Sonner : public Widget {
    public:
        static constexpr hcpp::size_t max_toasts = 4;

        Sonner() noexcept = default;

        bool push(hcpp::StringView title, hcpp::StringView description,
                  hcpp::u32 now_tick) noexcept;
        void tick(hcpp::u32 now_tick) noexcept;  // expire old toasts
        hcpp::size_t visible_count() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char titles_[max_toasts][40] = {};
        char descs_[max_toasts][80] = {};
        hcpp::u32 born_[max_toasts] = {};
        hcpp::size_t count_ = 0;
        static constexpr hcpp::u32 lifetime_ticks = 240;
    };

}  // namespace hype::ui
