// Port: the interface's plane in a frame of another shape than 16:9 (aspect = wide, set wide): its scissors, and the
// quads that cover all of it. The
// interface camera and the second flat camera show the plane at the frame's ratio r around the target's middle
// (resolution.c rt_wide_flat_w8, rt_wide_dirty_w8): a taller frame shows more rows, so the plane's rows shrink by
// r / (16/9); a wider one more columns, so its columns shrink by (16/9) / r. The game still sets the scissors of what
// it draws there as if the plane filled the target; wide_scissor_px takes them to where the plane is drawn. A quad
// that covers the whole plane (a dim veil behind a tutorial or a case's results, a transition, a picture of the
// screen) is meant to cover the screen, and stops at the plane's edges instead; wide_quad_covers finds one and
// wide_cover_viewport draws it as the first flat camera would, the plane filling the target. Pure, for
// tests/wide_scissor_check.c; vk_exec.c vk_exec_draw_scissor and vk_exec_draw.c plane_cover are the callers.
#pragma once

#include <math.h>
#include <stdint.h>

typedef struct { int64_t x0, y0, x1, y1; } WideRect;   // target pixels, [x0, x1) x [y0, y1), before clamping

// The scissor (x, y, w, h) in the game's units of a target tw x th of them, scale pixels to a unit (VkExec.pass_scale,
// 1 or more), for a frame of ratio r. r 0 or 16:9 and a scissor that holds the whole target keep the edges as they
// were (each rounded to the nearest pixel); otherwise both edges are moved and rounded outwards, so a glyph at the
// edge of the box keeps its last pixel row or column.
static inline WideRect wide_scissor_px(int32_t x, int32_t y, int32_t w, int32_t h, double tw, double th, double scale,
                                       float r) {
    const float s = 16.0f / 9.0f;   // resolution.c WIDE_16X9, compared as rt_wide_flat_w8 does
    double x0 = x, y0 = y, x1 = (double)x + w, y1 = (double)y + h;
    int whole = x0 <= 0 && y0 <= 0 && x1 >= tw && y1 >= th;
    if (r <= 0 || r == s || whole)
        return (WideRect){llround(x0 * scale), llround(y0 * scale), llround(x1 * scale), llround(y1 * scale)};
    if (r < s) {
        double k = (double)r / s, m = th * 0.5;
        y0 = m + (y0 - m) * k, y1 = m + (y1 - m) * k;
    } else {
        double k = (double)s / r, m = tw * 0.5;
        x0 = m + (x0 - m) * k, x1 = m + (x1 - m) * k;
    }
    // a thousandth of a pixel first: r and 16:9 are floats (1.6f / (16.0f / 9.0f) is 0.9000000071), and an edge they
    // put a hair past a whole pixel stays on it
    const double eps = 1e-3;
    return (WideRect){(int64_t)floor(x0 * scale + eps), (int64_t)floor(y0 * scale + eps),
                      (int64_t)ceil(x1 * scale - eps), (int64_t)ceil(y1 * scale - eps)};
}

// The first n vertices of a quad (x and y at pos[i * stride] and pos[i * stride + 1]) taken through the first two rows
// of a row-major 3x4 matrix m (x' = m[0] x + m[1] y + m[3], y' = m[4] x + m[5] y + m[7]): 1 when they reach every edge
// of the 1280x720 plane, give or take 10 units (the veil behind a tutorial is 1280 x 710).
static inline int wide_quad_covers(const float *pos, int n, int stride, const float m[8]) {
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    for (int i = 0; i < n; i++) {
        float px = pos[i * stride], py = pos[i * stride + 1];
        float x = m[0] * px + m[1] * py + m[3], y = m[4] * px + m[5] * py + m[7];
        if (!(x == x && y == y)) return 0;   // NaN
        x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1;
        y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
    }
    return n >= 3 && x0 <= 10 && x1 >= 1270 && y0 <= 10 && y1 >= 700;
}

// The viewport (x, y, w, h, in the target's pixels; h may be negative, as a flipped one is) of a quad drawn through a
// camera that shows the plane at ratio r, scaled around its middle to what the first flat camera draws: by (16/9) / r
// on the rows of a taller frame, by r / (16/9) on the columns of a wider one. r 0 or 16:9: unchanged.
static inline void wide_cover_viewport(float r, float *x, float *y, float *w, float *h) {
    const float s = 16.0f / 9.0f;
    if (r <= 0 || r == s) return;
    float *o = r < s ? y : x, *e = r < s ? h : w, f = r < s ? s / r : r / s;
    *o += *e * (1 - f) * 0.5f;
    *e *= f;
}
