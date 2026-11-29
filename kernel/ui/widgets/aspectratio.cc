#include "kernel/ui/widgets/aspectratio.h"

namespace hype::ui {

    AspectRatio::AspectRatio(hcpp::u32 w, hcpp::u32 h) noexcept {
        set_ratio(w, h);
    }

    void AspectRatio::set_ratio(hcpp::u32 w, hcpp::u32 h) noexcept {
        if (w != 0 && h != 0) { rw_ = w; rh_ = h; }
    }

    void AspectRatio::set_content(Widget* content) noexcept {
        content_ = content;
        if (content != nullptr) add_child(content);
    }

    Size AspectRatio::measure(Size available) noexcept {
        const hcpp::i32 w = available.width > 0 ? available.width : 320;
        return Size{w, w * static_cast<hcpp::i32>(rh_) /
                          static_cast<hcpp::i32>(rw_)};
    }

    void AspectRatio::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        if (content_ != nullptr) content_->layout_tree(rect);
    }

}  // namespace hype::ui
