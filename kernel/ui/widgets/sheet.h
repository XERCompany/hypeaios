#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    enum class SheetSide : hcpp::u8 { Left, Right, Top, Bottom };

    // shadcn sheet — edge-anchored slide-over panel over a scrim;
    // content slot holds children, close button in the corner
    class Sheet : public Widget {
    public:
        Sheet() noexcept = default;

        void set_side(SheetSide side) noexcept;
        SheetSide side() const noexcept;
        void set_open(bool open) noexcept;
        bool open() const noexcept;
        void set_title(hcpp::StringView title) noexcept;

        // panel rect for a screen of these dimensions
        Rect panel_rect(hcpp::i32 screen_w, hcpp::i32 screen_h) const noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        SheetSide side_ = SheetSide::Right;
        bool open_ = false;
        char title_[48] = {};
    };

}  // namespace hype::ui
