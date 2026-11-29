#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn avatar — circular identity chip: monogram initials fallback,
    // accent-soft wash, ring on focus/selected state
    class Avatar : public Widget {
    public:
        Avatar() noexcept = default;
        explicit Avatar(hcpp::StringView name) noexcept;

        void set_name(hcpp::StringView name) noexcept;
        hcpp::StringView name() const noexcept;
        void set_ring(bool ring) noexcept;
        bool ring() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char name_[32] = {};
        bool ring_ = false;
    };

}  // namespace hype::ui
