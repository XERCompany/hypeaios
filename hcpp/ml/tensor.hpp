#pragma once
#include "hcpp/types.hpp"
namespace hcpp::ml {
    void matvec(float* out, const float* mat, const float* vec,
                int rows, int cols) noexcept;
    void matmul(float* out, const float* a, const float* b,
                int m, int k, int n) noexcept;
    void relu(float* v, int n) noexcept;
    void softmax(float* v, int n) noexcept;
    bool tensor_selftest() noexcept;
}
