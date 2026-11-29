#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"

namespace hype::ui {

    // shadcn alert-dialog — modal confirmation: title + description,
    // cancel (ghost) and action (destructive/accent) buttons, scrim
    // handled by the host overlay
    class AlertDialog : public Widget {
    public:
        enum class Result : hcpp::u8 { None, Cancel, Action };

        AlertDialog() noexcept = default;

        void set_title(hcpp::StringView title) noexcept;
        void set_description(hcpp::StringView description) noexcept;
        void set_labels(hcpp::StringView cancel, hcpp::StringView action) noexcept;
        void set_open(bool open) noexcept;
        bool open() const noexcept;
        Result take_result() noexcept;   // reads and clears
        Rect cancel_rect() const noexcept;
        Rect action_rect() const noexcept;

        Size measure(Size available) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        char title_[48] = {};
        char description_[128] = {};
        char cancel_[16] = {'C','a','n','c','e','l','\0'};
        char action_[16] = {'O','K','\0'};
        bool open_ = false;
        Result result_ = Result::None;
    };

}  // namespace hype::ui
