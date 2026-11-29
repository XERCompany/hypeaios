#pragma once
#include "hcpp/types.hpp"
namespace hype::gfx {
    // software 3d rasterizer: mat4 transform pipeline, perspective-
    // correct triangle fill with z-buffer. operates on a raw argb
    // target + float depth buffer. no third-party anything.
    struct Vec3 { float x, y, z; };
    struct Vec4 { float x, y, z, w; };
    struct Mat4 { float m[16]; };  // column-major

    Mat4 mat4_identity() noexcept;
    Mat4 mat4_mul(Mat4 a, Mat4 b) noexcept;
    Mat4 mat4_perspective(float fov_y, float aspect, float zn, float zf) noexcept;
    Mat4 mat4_translate(Vec3 t) noexcept;
    Mat4 mat4_rotate_y(float angle) noexcept;
    Mat4 mat4_rotate_x(float angle) noexcept;
    Vec4 mat4_apply(Mat4 m, Vec4 v) noexcept;

    struct RasterTarget {
        hcpp::u32* color;   // argb pixels
        float* depth;       // same size
        hcpp::u32 width, height;
    };

    void raster_clear(RasterTarget& t, hcpp::u32 argb) noexcept;
    // projective triangle with per-vertex z; flat color v1, z-tested
    void raster_triangle(RasterTarget& t, Vec4 v0, Vec4 v1, Vec4 v2,
                         hcpp::u32 argb) noexcept;
    // full pipeline helper: transform mesh positions by mvp and draw
    void raster_mesh(RasterTarget& t, const Vec3* verts, const int* idx,
                     hcpp::size_t tri_count, Mat4 mvp, hcpp::u32 argb) noexcept;

    bool raster_selftest() noexcept;
}
