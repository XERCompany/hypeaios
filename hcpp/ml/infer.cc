#include "infer.hpp"
#include "kernel/serial.hpp"

// hcpp/ml inference engine — per the wave-3 ml plan: inference-only
// network execution on tensor primitives. model format facts (our
// own documented layout, no third-party formats in v1): layer count,
// then per layer — input/output dims, activation kind, weight blob
// (dense layers only in v1). weights loaded from a flat payload —
// .hxm (hypeai ml) container documented here. consumers: generative
// audio experiments, speech enhancement, ui intelligence far-queue.

namespace hcpp::ml {
    bool infer_load(const u8* data, size_t len, InferModel& out) noexcept {
        if (len < 8 || data == nullptr) return false;
        // 'HXML' magic + version + layer count — format facts
        if (data[0] != 'H' || data[1] != 'X' || data[2] != 'M' ||
            data[3] != 'L') return false;
        out.version = data[4];
        out.layers = data[5];
        if (out.layers > 16) return false;
        // layer descriptors: 12 bytes each — in_dim, out_dim,
        // activation, weight offset — format facts
        if (len < 8 + out.layers * 12) return false;
        for (int i = 0; i < out.layers; ++i) {
            const u8* d = data + 8 + i * 12;
            out.desc[i].in_dim = static_cast<u16>(d[0] | (d[1] << 8));
            out.desc[i].out_dim = static_cast<u16>(d[2] | (d[3] << 8));
            out.desc[i].activation = d[4];
            out.desc[i].woff = static_cast<u32>(
                d[5] | (d[6] << 8) | (d[7] << 16) |
                (static_cast<u32>(d[8]) << 24));
        }
        out.blob = data;
        out.blob_len = len;
        out.valid = true;
        return true;
    }
    bool infer_run(const InferModel& model, const float* input,
                   float* output, float* scratch_a, float* scratch_b,
                   int scratch_cap) noexcept {
        if (!model.valid || input == nullptr) return false;
        const float* cur = input;
        float* bufs[2] = {scratch_a, scratch_b};
        int curbuf = 0;
        int curdim = model.desc[0].in_dim;
        for (int l = 0; l < model.layers; ++l) {
            const auto& d = model.desc[l];
            if (d.out_dim > scratch_cap || curdim > scratch_cap)
                return false;
            const float* w = reinterpret_cast<const float*>(
                model.blob + d.woff);
            matvec(bufs[curbuf], w, cur, d.out_dim, d.in_dim);
            // activation kinds: 0 none, 1 relu, 2 softmax — facts
            if (d.activation == 1) relu(bufs[curbuf], d.out_dim);
            else if (d.activation == 2) softmax(bufs[curbuf], d.out_dim);
            cur = bufs[curbuf];
            curbuf ^= 1;
            curdim = d.out_dim;
        }
        for (int i = 0; i < curdim; ++i) output[i] = cur[i];
        return true;
    }
    bool infer_selftest() noexcept {
        // model: 1 layer dense 2->1 relu, weights at offset 20
        u8 model[64] = {};
        model[0] = 'H'; model[1] = 'X'; model[2] = 'M'; model[3] = 'L';
        model[4] = 1; model[5] = 1;
        model[8] = 2; model[10] = 1;   // in2 out1
        model[12] = 1;                  // relu
        model[13] = 20;                 // woff
        float* w = reinterpret_cast<float*>(model + 20);
        w[0] = 1.0f; w[1] = 1.0f;
        InferModel m;
        bool ok = infer_load(model, sizeof model, m) && m.valid &&
                  m.layers == 1 && m.desc[0].in_dim == 2;
        const float in[2] = {3, 4};
        float out[4] = {};
        float sa[16] = {}, sb[16] = {};
        ok = ok && infer_run(m, in, out, sa, sb, 16) &&
             out[0] == 7.0f;
        serial::write(ok ? "infer selftest=ok\r\n" :
                           "infer selftest=fail\r\n");
        return ok;
    }
}
