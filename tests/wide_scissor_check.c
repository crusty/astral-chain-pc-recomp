// runtime/wide_scissor.h's wide_scissor_px: the interface plane's scissors for frames of other shapes than 16:9,
// against values worked out by hand from y' = H/2 + (y - H/2) * (r / (16/9)) for a taller frame and
// x' = W/2 + (x - W/2) * ((16/9) / r) for a wider one, edges rounded outwards. Built and run by
// tests/wide_scissor_check.py; prints each mismatch and exits 1 on any.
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
    if (!fails) printf("wide_scissor_check: all match\n");
    return fails ? 1 : 0;
}
