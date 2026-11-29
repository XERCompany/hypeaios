#pragma once

#include "hcpp/types.hpp"
#include "hcpp/string_view.hpp"
#include "kernel/ui/geometry.h"
#include "kernel/ui/widget.h"
#include "kernel/ui/widgets/textinput.h"

namespace hype::ui {

    // shadcn input-group — text input with prefix/suffix addons joined
    // into one bordered control (icons, kbd hints, unit labels)
    class InputGroup : public Widget {
    public:
        InputGroup() noexcept = default;

        TextInput& input() noexcept;
        void set_prefix(hcpp::StringView text) noexcept;
        void set_suffix(hcpp::StringView text) noexcept;

        Size measure(Size available) noexcept override;
        void layout(const Rect& rect) noexcept override;
        void paint(Canvas& canvas) noexcept override;
        bool handle_key(char ascii) noexcept override;

    private:
        TextInput input_;
        char prefix_[16] = {};
        char suffix_[16] = {};
    };

}  // namespace hype::ui
