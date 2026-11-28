#pragma once
#include "hcpp/types.hpp"
namespace hype::input {
    void keyring_initialize() noexcept;
    hcpp::size_t keyring_count() noexcept;
    char keyring_peek(hcpp::size_t index) noexcept;
    // Removes and returns the oldest queued ascii, or 0 when empty.
    char keyring_pop() noexcept;
}  // namespace hype::input
