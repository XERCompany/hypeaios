#include "kernel/input/keyring.h"

#include "kernel/functionemitkeys.h"
#include "kernel/input/scancode.h"
namespace hype::input {
    namespace {
        constexpr hcpp::size_t capacity = 64;
        char keys[capacity];
        hcpp::size_t count;
        void handler(void*, const InputEvent& e) noexcept {
            if (e.type == InputEventType::Key && e.value == static_cast<hcpp::u32>(KeyState::Pressed)) {
                char c = scancode_last_ascii();
                // Arrow keys carry no ascii — the setup wizard needs them
                // for list navigation, so they enter the ring as sentinel
                // control bytes (1=up 2=down 3=left 4=right) that no
                // printable-ascii consumer will mistake for text.
                if (c == 0) {
                    switch (e.code) {
                        case 72: c = 1; break;  // up
                        case 80: c = 2; break;  // down
                        case 75: c = 3; break;  // left
                        case 77: c = 4; break;  // right
                        default: break;
                    }
                }
                if (c && count < capacity) keys[count++] = c;
            }
        }
    }  // namespace
    void keyring_initialize() noexcept {
        count = 0;
        subscribe_keys(handler, nullptr);
    }
    hcpp::size_t keyring_count() noexcept { return count; }
    char keyring_peek(hcpp::size_t i) noexcept { return i < count ? keys[i] : 0; }

    char keyring_pop() noexcept {
        if (count == 0) return 0;
        const char out = keys[0];
        for (hcpp::size_t i = 1; i < count; ++i) keys[i - 1] = keys[i];
        --count;
        return out;
    }
}  // namespace hype::input
