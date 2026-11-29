#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn kbd — keyboard key chip: small bordered inset box with
    // the key glyph, muted background, monospace feel
    class Kbd : public Widget {
    public:
        Kbd() noexcept = default;
        explicit Kbd(hcpp::StringView keys) noexcept;

        void set_keys(hcpp::StringView keys) noexcept;
        hcpp::StringView keys() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        char keys_[16] = {};
    };

}  // namespace hype::ui
