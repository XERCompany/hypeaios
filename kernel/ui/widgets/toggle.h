#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn toggle — a press-state button: bordered ghost chip that
    // latches pressed/unpressed, accent-soft fill while on
    class Toggle : public Widget {
    public:
        Toggle() noexcept = default;
        explicit Toggle(hcpp::StringView text) noexcept;

        void set_text(hcpp::StringView text) noexcept;
        hcpp::StringView text() const noexcept;
        void set_pressed(bool pressed) noexcept;
        bool pressed() const noexcept;
        bool toggle() noexcept;  // flips, returns new state

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        char text_[32] = {};
        bool pressed_ = false;
    };

}  // namespace hype::ui
