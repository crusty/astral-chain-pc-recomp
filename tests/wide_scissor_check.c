// runtime/wide_scissor.h: wide_scissor_px, the interface plane's scissors for frames of other shapes than 16:9, against
// values worked out by hand from y' = H/2 + (y - H/2) * (r / (16/9)) for a taller frame and
// x' = W/2 + (x - W/2) * ((16/9) / r) for a wider one, edges rounded outwards; wide_quad_covers on quads logged at
// 16:10 (the veils behind a tutorial and a case's results, a transition's turned quad, a letter); wide_cover_viewport
// against viewports worked out by hand. Built and run by tests/wide_scissor_check.py; prints each mismatch and exits 1
// on any.
#include <stdio.h>

#include "wide_scissor.h"

static int fails;

static void check(const char *what, int32_t x, int32_t y, int32_t w, int32_t h, double scale, float r, int64_t x0,
                  int64_t y0, int64_t x1, int64_t y1) {
    WideRect e = wide_scissor_px(x, y, w, h, 1280, 720, scale, r);
    if (e.x0 != x0 || e.y0 != y0 || e.x1 != x1 || e.y1 != y1) {
        printf("%s: scissor %d,%d %dx%d scale %.2f ratio %.4f: got %lld,%lld..%lld,%lld, want %lld,%lld..%lld,%lld\n",
               what, x, y, w, h, scale, r, (long long)e.x0, (long long)e.y0, (long long)e.x1, (long long)e.y1,
               (long long)x0, (long long)y0, (long long)x1, (long long)y1);
        fails++;
    }
}

int main(void) {
    const float r1610 = 16.0f / 10.0f, r43 = 4.0f / 3.0f, r169 = 16.0f / 9.0f, r219 = 21.0f / 9.0f, r329 = 32.0f / 9.0f;

    // 16:10, the rows shrink by 0.9 around row 360 (the table of issue #119); the columns stay
    check("16:10 table", 100, 60, 400, 600, 1, r1610, 100, 90, 500, 630);
    check("16:10 table", 100, 180, 400, 380, 1, r1610, 100, 198, 500, 540);
    check("16:10 middle", 0, 300, 1280, 120, 1, r1610, 0, 306, 1280, 414);
    check("16:10 top edge", 0, 0, 1280, 40, 1, r1610, 0, 36, 1280, 72);
    check("16:10 bottom edge", 0, 680, 1280, 40, 1, r1610, 0, 648, 1280, 684);
    check("16:10 left edge", 0, 137, 442, 35, 1, r1610, 0, 159, 442, 191);   // 159.3 down, 190.8 up
    check("16:10 right edge", 968, 336, 312, 128, 1, r1610, 968, 338, 1280, 454);   // 338.4 down, 453.6 up
    check("16:10 scale 1.5", 100, 60, 400, 600, 1.5, r1610, 150, 135, 750, 945);
    // 4:3, the rows shrink by 0.75
    check("4:3 top and bottom", 100, 0, 200, 720, 1, r43, 100, 90, 300, 630);
    check("4:3 middle", 100, 340, 200, 40, 1, r43, 100, 345, 300, 375);
    // 16:9 and no ratio: as the game gave it, rounded to the nearest pixel at a scale
    check("16:9", 100, 60, 400, 600, 1, r169, 100, 60, 500, 660);
    check("no ratio", 100, 60, 400, 600, 1, 0, 100, 60, 500, 660);
    check("no ratio scale 1.5", 101, 61, 401, 601, 1.5, 0, 152, 92, 753, 993);   // 151.5 and 91.5 to the nearest
    // 21:9, the columns shrink by 16/21 around column 640; the rows stay
    check("21:9 left edge", 0, 0, 100, 720, 1, r219, 152, 0, 229, 720);       // 152.38 down, 228.57 up
    check("21:9 right edge", 1180, 100, 100, 200, 1, r219, 1051, 100, 1128, 300);   // 1051.43 down, 1127.62 up
    // 32:9, the columns shrink by half
    check("32:9 left edge", 0, 0, 100, 720, 1, r329, 320, 0, 370, 720);
    check("32:9 right edge", 1180, 0, 100, 720, 1, r329, 910, 0, 960, 720);
    check("32:9 middle", 600, 300, 80, 120, 1, r329, 620, 300, 660, 420);
    // a scissor that holds the whole target is left as it is at every ratio
    const float all[] = {r1610, r43, r169, r219, r329};
    for (unsigned i = 0; i < sizeof all / sizeof *all; i++) {
        check("whole target", 0, 0, 1280, 720, 1, all[i], 0, 0, 1280, 720);
        check("past the target", -10, -10, 2000, 2000, 1, all[i], -10, -10, 1990, 1990);
        check("whole target scale 1.5", 0, 0, 1280, 720, 1.5, all[i], 0, 0, 1920, 1080);
    }

    // quads as the game drew them through the second flat camera: their corners (4 of 16 floats each) and the first
    // two rows of their matrix
    struct { const char *what; float pos[4][2], m[8]; int want; } quads[] = {
        {"tutorial veil 1280 x 710, turned over", {{-640, -355}, {640, -355}, {-640, 355}, {640, 355}},
         {-1, 0, 0, 640, 0, -1, 0, 355}, 1},
        {"plane 1284 x 724", {{-642, -362}, {642, -362}, {-642, 362}, {642, 362}}, {1, 0, 0, 640, 0, 1, 0, 360}, 1},
        {"plane from its corner", {{0, 0}, {1280, 0}, {0, 720}, {1280, 720}}, {1, 0, 0, 0, 0, 1, 0, 0}, 1},
        {"results veil 1290 x 730", {{-645, -365}, {645, -365}, {-645, 365}, {645, 365}}, {1, 0, 0, 640, 0, 1, 0, 360}, 1},
        {"transition, turned, short of the sides", {{-640, -360}, {640, -360}, {-640, 360}, {640, 360}},
         {0.5f, 0.798661f, 0, 640, -0.866025f, 0.461107f, 0, 360}, 0},
        {"transition, turned, past every edge", {{-640, -360}, {640, -360}, {-640, 360}, {640, 360}},
         {0.5f, 1.81865f, 0, 640, -0.866025f, 1.05f, 0, 360}, 1},
        {"a letter", {{-9, -10}, {-8, -10}, {-9, -5}, {-8, -5}}, {1, 0, 0, 1054, 0, 1, 0, 735}, 0},
        {"the top half", {{-640, -360}, {640, -360}, {-640, 0}, {640, 0}}, {1, 0, 0, 640, 0, 1, 0, 360}, 0},
        {"a box in the middle", {{-300, -200}, {300, -200}, {-300, 200}, {300, 200}}, {1, 0, 0, 640, 0, 1, 0, 360}, 0},
    };
    for (unsigned i = 0; i < sizeof quads / sizeof *quads; i++) {
        float v[4 * 16] = {0};
        for (int j = 0; j < 4; j++) v[16 * j] = quads[i].pos[j][0], v[16 * j + 1] = quads[i].pos[j][1];
        int got = wide_quad_covers(v, 4, 16, quads[i].m);
        if (got != quads[i].want) printf("quad %s: got %d, want %d\n", quads[i].what, got, quads[i].want), fails++;
        if (wide_quad_covers(v, 2, 16, quads[i].m)) printf("quad %s: two vertices cover the plane\n", quads[i].what), fails++;
    }
    float nan[4 * 16] = {0}, eye[8] = {1, 0, 0, 0, 0, 1, 0, 0};
    nan[0] = nan[1] = 0.0f / 0.0f;
    if (wide_quad_covers(nan, 4, 16, eye)) printf("quad of NaN covers the plane\n"), fails++;

    // viewports: the 1280x720 target, upright and turned over (negative height), at each shape
    struct { const char *what; float r, in[4], want[4]; } vps[] = {
        {"16:10", r1610, {0, 0, 1280, 720}, {0, -40, 1280, 800}},
        {"16:10 turned over", r1610, {0, 720, 1280, -720}, {0, 760, 1280, -800}},
        {"4:3", r43, {0, 0, 1280, 720}, {0, -120, 1280, 960}},
        {"16:9", r169, {0, 0, 1280, 720}, {0, 0, 1280, 720}},
        {"no ratio", 0, {0, 0, 1280, 720}, {0, 0, 1280, 720}},
        {"21:9", r219, {0, 0, 1280, 720}, {-200, 0, 1680, 720}},
        {"32:9", r329, {0, 0, 1280, 720}, {-640, 0, 2560, 720}},
        {"16:10 scale 1.5", r1610, {0, 0, 1920, 1080}, {0, -60, 1920, 1200}},
    };
    for (unsigned i = 0; i < sizeof vps / sizeof *vps; i++) {
        float x = vps[i].in[0], y = vps[i].in[1], w = vps[i].in[2], h = vps[i].in[3];
        wide_cover_viewport(vps[i].r, &x, &y, &w, &h);
        float got[4] = {x, y, w, h};
        for (int j = 0; j < 4; j++)
            if (fabsf(got[j] - vps[i].want[j]) > 0.01f) {
                printf("viewport %s: got %.3f,%.3f %.3fx%.3f, want %.3f,%.3f %.3fx%.3f\n", vps[i].what, x, y, w, h,
                       vps[i].want[0], vps[i].want[1], vps[i].want[2], vps[i].want[3]);
                fails++;
                break;
            }
    }
    if (!fails) printf("wide_scissor_check: all match\n");
    return fails ? 1 : 0;
}
