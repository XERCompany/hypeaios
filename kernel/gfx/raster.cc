#include "raster.h"
#include "kernel/serial.hpp"
namespace hype::gfx {
    Mat4 mat4_identity() noexcept {
        Mat4 m{};
        m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.f;
        return m;
    }
    Mat4 mat4_mul(Mat4 a, Mat4 b) noexcept {
        Mat4 r{};
        for (int c = 0; c < 4; ++c)
            for (int row = 0; row < 4; ++row) {
                float acc = 0;
                for (int k = 0; k < 4; ++k)
                    acc += a.m[k * 4 + row] * b.m[c * 4 + k];
                r.m[c * 4 + row] = acc;
            }
        return r;
    }
    Mat4 mat4_perspective(float fov_y, float aspect, float zn, float zf) noexcept {
        // tan(fov/2) via series
        float x = fov_y * 0.5f;
        float sx = x, term = x;
        const float x2 = x * x;
        for (int k = 1; k < 7; ++k) { term *= -x2 / ((2 * k) * (2 * k + 1)); sx += term; }
        float cx = 1.f; term = 1.f;
        for (int k = 1; k < 7; ++k) { term *= -x2 / ((2 * k - 1) * (2 * k)); cx += term; }
        const float t = sx / cx;
        Mat4 m{};
        m.m[0] = 1.f / (aspect * t);
        m.m[5] = 1.f / t;
        m.m[10] = zf / (zn - zf);
        m.m[11] = -1.f;
        m.m[14] = zn * zf / (zn - zf);
        return m;
    }
    Mat4 mat4_translate(Vec3 v) noexcept {
        Mat4 m = mat4_identity();
        m.m[12] = v.x; m.m[13] = v.y; m.m[14] = v.z;
        return m;
    }
    namespace {
        float sincos_s(float x, bool cos_part) noexcept {
            while (x > 3.14159265f) x -= 6.28318531f;
            while (x < -3.14159265f) x += 6.28318531f;
            if (!cos_part) {
                const float x2 = x * x;
                float term = x, sum = x;
                for (int k = 1; k < 7; ++k) { term *= -x2 / ((2 * k) * (2 * k + 1)); sum += term; }
                return sum;
            }
            const float x2 = x * x;
            float term = 1.f, sum = 1.f;
            for (int k = 1; k < 7; ++k) { term *= -x2 / ((2 * k - 1) * (2 * k)); sum += term; }
            return sum;
        }
    }
    Mat4 mat4_rotate_y(float a) noexcept {
        Mat4 m = mat4_identity();
        const float c = sincos_s(a, true), s = sincos_s(a, false);
        m.m[0] = c; m.m[8] = s; m.m[2] = -s; m.m[10] = c;
        return m;
    }
    Mat4 mat4_rotate_x(float a) noexcept {
        Mat4 m = mat4_identity();
        const float c = sincos_s(a, true), s = sincos_s(a, false);
        m.m[5] = c; m.m[9] = -s; m.m[6] = s; m.m[10] = c;
        return m;
    }
    Vec4 mat4_apply(Mat4 m, Vec4 v) noexcept {
        Vec4 r;
        r.x = m.m[0] * v.x + m.m[4] * v.y + m.m[8] * v.z + m.m[12] * v.w;
        r.y = m.m[1] * v.x + m.m[5] * v.y + m.m[9] * v.z + m.m[13] * v.w;
        r.z = m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14] * v.w;
        r.w = m.m[3] * v.x + m.m[7] * v.y + m.m[11] * v.z + m.m[15] * v.w;
        return r;
    }
    void raster_clear(RasterTarget& t, hcpp::u32 argb) noexcept {
        for (hcpp::u32 i = 0; i < t.width * t.height; ++i) {
            t.color[i] = argb;
            t.depth[i] = 1e30f;
        }
    }
    void raster_triangle(RasterTarget& t, Vec4 v0, Vec4 v1, Vec4 v2,
                         hcpp::u32 argb) noexcept {
        // ndc -> screen with perspective divide
        auto project = [&](Vec4 v, float& sx, float& sy, float& sz) -> bool {
            if (v.w <= 0.0001f) return false;
            sx = (v.x / v.w * 0.5f + 0.5f) * t.width;
            sy = (0.5f - v.y / v.w * 0.5f) * t.height;
            sz = v.z / v.w;
            return true;
        };
        float x0, y0, z0, x1, y1, z1, x2, y2, z2;
        if (!project(v0, x0, y0, z0)) return;
        if (!project(v1, x1, y1, z1)) return;
        if (!project(v2, x2, y2, z2)) return;
        const float minx = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2);
        const float maxx = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
        const float miny = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
        const float maxy = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
        const int ix0 = static_cast<int>(minx) - 1 < 0 ? 0 : static_cast<int>(minx) - 1;
        const int ix1 = static_cast<int>(maxx) + 2 > static_cast<int>(t.width) ? t.width : static_cast<hcpp::u32>(maxx) + 2;
        const int iy0 = static_cast<int>(miny) - 1 < 0 ? 0 : static_cast<int>(miny) - 1;
        const int iy1 = static_cast<int>(maxy) + 2 > static_cast<int>(t.height) ? t.height : static_cast<hcpp::u32>(maxy) + 2;
        const float denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
        if (denom == 0.f) return;
        for (int py = iy0; py < iy1; ++py)
            for (int px = ix0; px < ix1; ++px) {
                const float fx = px + 0.5f, fy = py + 0.5f;
                const float w0 = ((y1 - y2) * (fx - x2) + (x2 - x1) * (fy - y2)) / denom;
                const float w1 = ((y2 - y0) * (fx - x2) + (x0 - x2) * (fy - y2)) / denom;
                const float w2 = 1.f - w0 - w1;
                if (w0 < 0.f || w1 < 0.f || w2 < 0.f) continue;
                const float z = w0 * z0 + w1 * z1 + w2 * z2;
                float& dp = t.depth[py * t.width + px];
                if (z < dp) {
                    dp = z;
                    t.color[py * t.width + px] = argb;
                }
            }
    }
    void raster_mesh(RasterTarget& t, const Vec3* verts, const int* idx,
                     hcpp::size_t tri_count, Mat4 mvp, hcpp::u32 argb) noexcept {
        for (hcpp::size_t i = 0; i < tri_count; ++i) {
            Vec4 a{verts[idx[i * 3]].x, verts[idx[i * 3]].y, verts[idx[i * 3]].z, 1.f};
            Vec4 b{verts[idx[i * 3 + 1]].x, verts[idx[i * 3 + 1]].y, verts[idx[i * 3 + 1]].z, 1.f};
            Vec4 c{verts[idx[i * 3 + 2]].x, verts[idx[i * 3 + 2]].y, verts[idx[i * 3 + 2]].z, 1.f};
            raster_triangle(t, mat4_apply(mvp, a), mat4_apply(mvp, b),
                            mat4_apply(mvp, c), argb);
        }
    }
    bool raster_selftest() noexcept {
        // offscreen 64x64: rotating-cube probe — a centered cube must
        // cover the center pixel, and its center depth must be nearer
        // than the background
        static hcpp::u32 fb[64 * 64];
        static float zb[64 * 64];
        RasterTarget t{fb, zb, 64, 64};
        raster_clear(t, 0xFF000000);
        const Vec3 v[8] = {
            {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
            {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
        };
        const int idx[12 * 3] = {
            0,1,2, 0,2,3, 4,6,5, 4,7,6,
            0,4,5, 0,5,1, 2,6,7, 2,7,3,
            0,3,7, 0,7,4, 1,5,6, 1,6,2
        };
        Mat4 mvp = mat4_mul(mat4_perspective(1.0f, 1.f, 0.1f, 100.f),
                            mat4_translate(Vec3{0, 0, -4}));
        raster_mesh(t, v, idx, 12, mvp, 0xFFFF4444);
        const hcpp::u32 center = fb[32 * 64 + 32];
        const bool ok = center == 0xFFFF4444 &&
                        zb[32 * 64 + 32] < 1e29f &&
                        fb[0] == 0xFF000000;
        serial::write(ok ? "raster selftest=ok\r\n" : "raster selftest=fail\r\n");
        return ok;
    }
}
