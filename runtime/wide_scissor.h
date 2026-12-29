// Port: a scissor of the interface's plane in a frame of another shape than 16:9 (aspect = wide, set wide). The
// interface camera and the second flat camera show the plane at the frame's ratio r around the target's middle
// (resolution.c rt_wide_flat_w8, rt_wide_dirty_w8): a taller frame shows more rows, so the plane's rows shrink by
// r / (16/9); a wider one more columns, so its columns shrink by (16/9) / r. The game still sets the scissors of what
// it draws there as if the plane filled the target; this takes them to where the plane is drawn. Pure, for
// tests/wide_scissor_check.c; vk_exec.c vk_exec_draw_scissor is its caller.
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
