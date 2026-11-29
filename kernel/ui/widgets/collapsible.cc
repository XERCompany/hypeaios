#include "kernel/ui/widgets/collapsible.h"

namespace hype::ui {

    void Collapsible::set_content(Widget* content) noexcept {
        content_ = content;
        if (content != nullptr) {
            add_child(content);
            content->set_visible(open_);
        }
    }

    void Collapsible::set_open(bool open) noexcept {
        open_ = open;
        if (content_ != nullptr) content_->set_visible(open);
    }

    bool Collapsible::open() const noexcept { return open_; }

    bool Collapsible::toggle() noexcept {
        set_open(!open_);
        return open_;
    }

    Size Collapsible::measure(Size available) noexcept {
        if (!open_ || content_ == nullptr) return Size{available.width, 0};
        const Size pref = content_->preferred_size();
        return Size{available.width, pref.height > 0 ? pref.height : 80};
    }

    void Collapsible::layout(const Rect& rect) noexcept {
        Widget::layout(rect);
        if (content_ != nullptr && open_) {
            content_->layout_tree(rect);
        }
    }

}  // namespace hype::ui
