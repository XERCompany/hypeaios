#include "tensor.hpp"
#include "kernel/serial.hpp"

// hcpp/ml tensor primitives — inference foundation per the wave-3 ml
// plan: matvec/matmul/relu/softmax on plain arrays, no dependencies,
// integer-quantized path later. primitives for a neural inference
// engine (neural vocoders, generative audio in the far queue).

namespace hcpp::ml {
    void matvec(float* out, const float* mat, const float* vec,
                int rows, int cols) noexcept {
        for (int r = 0; r < rows; ++r) {
            float acc = 0;
            for (int c = 0; c < cols; ++c)
                acc += mat[r * cols + c] * vec[c];
            out[r] = acc;
        }
    }
    void matmul(float* out, const float* a, const float* b,
                int m, int k, int n) noexcept {
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j) {
                float acc = 0;
                for (int p = 0; p < k; ++p)
                    acc += a[i * k + p] * b[p * n + j];
                out[i * n + j] = acc;
            }
    }
    void relu(float* v, int n) noexcept {
        for (int i = 0; i < n; ++i)
            if (v[i] < 0) v[i] = 0;
    }
    void softmax(float* v, int n) noexcept {
        float mx = v[0];
        for (int i = 1; i < n; ++i) if (v[i] > mx) mx = v[i];
        float sum = 0;
        for (int i = 0; i < n; ++i) {
            const float x = v[i] - mx;
            float e = 1.0f + x + x * x * 0.5f + x * x * x / 6.0f +
                      x * x * x * x / 24.0f;
            if (e < 0) e = 0;
            v[i] = e;
            sum += e;
        }
        if (sum > 0)
            for (int i = 0; i < n; ++i) v[i] /= sum;
    }
    bool tensor_selftest() noexcept {
        const float m[4] = {1, 2, 3, 4};
        const float v[2] = {1, 1};
        float out[2] = {};
        matvec(out, m, v, 2, 2);
        bool ok = out[0] == 3.0f && out[1] == 7.0f;
        float mm[4] = {};
        matmul(mm, m, m, 2, 2, 2);
        ok = ok && mm[0] == 7.0f && mm[1] == 10.0f && mm[2] == 15.0f && mm[3] == 22.0f;
        float rv[3] = {-1, 2, -3};
        relu(rv, 3);
        ok = ok && rv[0] == 0 && rv[1] == 2;
        float sv[3] = {1, 1, 1};
        softmax(sv, 3);
        ok = ok && sv[0] > 0.3f && sv[0] < 0.36f;
        serial::write(ok ? "tensor selftest=ok\r\n" :
                           "tensor selftest=fail\r\n");
        return ok;
    }
}
