#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn textarea — multiline text input: bordered surface, mono
    // content, line-wrapped rendering, caret at the end
    class Textarea : public Widget {
    public:
        static constexpr hcpp::size_t capacity = 512;

        Textarea() noexcept = default;

        void set_placeholder(hcpp::StringView placeholder) noexcept;
        hcpp::StringView text() const noexcept;
        hcpp::u32 length() const noexcept;
        void clear() noexcept;
        void set_focused(bool focused) noexcept;
        bool focused() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        char text_[capacity] = {};
        hcpp::u32 len_ = 0;
        char placeholder_[48] = {};
        bool focused_ = false;
    };

}  // namespace hype::ui
