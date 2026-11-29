#pragma once

#include "hcpp/types.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn pagination — «prev 1 2 … 10 next» row; current page is a
    // filled chip, others ghost, arrows at the edges
    class Pagination : public Widget {
    public:
        Pagination() noexcept = default;

        void set_pages(hcpp::u32 count) noexcept;
        hcpp::u32 pages() const noexcept;
        void set_current(hcpp::u32 page) noexcept;
        hcpp::u32 current() const noexcept;
        // returns target page for a click, 0 = no hit
        hcpp::u32 hit(hcpp::i32 x) const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;

    private:
        hcpp::u32 pages_ = 1;
        hcpp::u32 current_ = 1;
    };

}  // namespace hype::ui
