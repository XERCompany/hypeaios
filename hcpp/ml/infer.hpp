#pragma once
#include "hcpp/types.hpp"
#include "tensor.hpp"
namespace hcpp::ml {
    struct InferLayerDesc {
        hcpp::u16 in_dim = 0;
        hcpp::u16 out_dim = 0;
        hcpp::u8 activation = 0;
        hcpp::u32 woff = 0;
    };
    struct InferModel {
        hcpp::u8 version = 0;
        hcpp::u8 layers = 0;
        InferLayerDesc desc[16] = {};
        const hcpp::u8* blob = nullptr;
        hcpp::size_t blob_len = 0;
        bool valid = false;
    };
    bool infer_load(const hcpp::u8* data, hcpp::size_t len,
                    InferModel& out) noexcept;
    bool infer_run(const InferModel& model, const float* input,
                   float* output, float* scratch_a, float* scratch_b,
                   int scratch_cap) noexcept;
    bool infer_selftest() noexcept;
}
