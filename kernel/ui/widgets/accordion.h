#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn accordion — vertically stacked sections; a header row with
    // rotating chevron toggles its content region. Single-open mode
    // closes the previously expanded section (type="single" behavior).
    class Accordion : public Widget {
    public:
        static constexpr hcpp::size_t max_sections = 8;

        Accordion() noexcept = default;

        bool add_section(hcpp::StringView title, Widget* content) noexcept;
        hcpp::size_t section_count() const noexcept;
        void set_open(hcpp::u32 index, bool open) noexcept;
        bool is_open(hcpp::u32 index) const noexcept;
        void set_single(bool single) noexcept;  // type=single collapsible
        // rows are the click/key targets — hit-tested by the caller
        Rect header_rect(hcpp::u32 index) const noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        char titles_[max_sections][32] = {};
        Widget* content_[max_sections] = {};
        bool open_[max_sections] = {};
        hcpp::size_t count_ = 0;
        bool single_ = true;
        hcpp::u32 focused_ = 0;
        static constexpr hcpp::i32 header_h = 40;
    };

}  // namespace hype::ui
