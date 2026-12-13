/* Host check of the KITT geometry rules. Build: cc -I src tests/geometry.c src/kitt-geometry.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kitt-geometry.h"

static int failures;
#define CHECK(condition, ...) do { if (!(condition)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char steps[KITT_COLUMNS * KITT_MAX_SEGMENTS];
static unsigned char previous[KITT_COLUMNS * KITT_MAX_SEGMENTS];

static void levels(struct KittParams *p, const char *name)
{
    unsigned s = p->segments, level, c, r, graded = 0;

    memset(previous, 0, sizeof previous);
    for (level = 0; level <= KITT_LEVEL_MAX; level += 97)
    {
        kitt_steps(p, level, steps);
        for (c = 0; c < KITT_COLUMNS; c++)
            for (r = 0; r < s; r++)
            {
                unsigned char v = steps[c * s + r];

                CHECK(v < KITT_STEPS, "%s step range", name);
                CHECK(v >= previous[c * s + r], "%s level %u col %u row %u not monotonic", name, level, c, r);
                if (level == 0)
                    CHECK(v == 0, "%s level 0 lit", name);
                if (p->mirror)
                    CHECK(v == steps[c * s + s - 1 - r], "%s level %u col %u not mirrored", name, level, c);
                if (c != 1)
                    CHECK(v <= steps[s + r], "%s side above centre at level %u", name, level);
                CHECK(steps[0 * s + r] == steps[2 * s + r], "%s side columns differ", name);
                if (p->gradient == 0)
                    CHECK(v == 0 || v == KITT_STEPS - 1, "%s binary mode has step %u", name, v);
                if (v > 0 && v < KITT_STEPS - 1)
                    graded++;
            }
        memcpy(previous, steps, sizeof previous);
    }
    if (p->gradient > 0)
        CHECK(graded > 0, "%s never shows an intermediate step", name);
    kitt_steps(p, KITT_LEVEL_MAX, steps);
    for (r = 0; r < s; r++)
        CHECK(steps[s + r] == KITT_STEPS - 1, "%s centre row %u not full at the full level", name, r);
    if (p->side_ratio == 100)
        for (r = 0; r < s; r++)
            CHECK(steps[r] == KITT_STEPS - 1, "%s side row %u not full at ratio 100", name, r);
    if (p->side_ratio == 0)
        for (r = 0; r < s; r++)
            CHECK(steps[r] == 0, "%s side row %u lit at ratio 0", name, r);
    kitt_steps(p, KITT_LEVEL_MAX / 100, steps);
    CHECK(steps[s + (p->mirror ? s / 2 : s - 1)] > 0, "%s 1%% level leaves the first segment dark", name);
}

static void layout(struct KittParams *p, int width, int height)
{
    struct KittRect a, b;
    unsigned c, r, c2, r2;

    for (c = 0; c < KITT_COLUMNS; c++)
        for (r = 0; r < p->segments; r++)
        {
            CHECK(kitt_segment_rect(p, 10, 20, width, height, c, r, &a), "no rect %ux%u at %dx%d", c, r, width, height);
            CHECK(a.x0 >= 10 && a.x1 < 10 + width && a.y0 >= 20 && a.y1 < 20 + height && a.x0 <= a.x1 && a.y0 <= a.y1,
                  "rect %u,%u outside %dx%d", c, r, width, height);
            for (c2 = 0; c2 < KITT_COLUMNS; c2++)
                for (r2 = 0; r2 < p->segments; r2++)
                    if ((c2 != c || r2 != r) && kitt_segment_rect(p, 10, 20, width, height, c2, r2, &b))
                        CHECK(a.x1 < b.x0 || b.x1 < a.x0 || a.y1 < b.y0 || b.y1 < a.y0, "rects overlap at %dx%d", width, height);
        }
    kitt_segment_rect(p, 0, 0, width, height, 0, 0, &a);
    kitt_segment_rect(p, 0, 0, width, height, 2, 0, &b);
    CHECK(a.x0 - 0 - (width - 1 - b.x1) <= 1 && (width - 1 - b.x1) - a.x0 <= 1, "group not centred at %dx%d", width, height);
}

int main(void)
{
    struct KittParams p;
    unsigned long colors[KITT_STEPS];
    int w, h, segments, gradient;

    kitt_default(&p);
    kitt_normalize(&p);
    levels(&p, "default");
    for (segments = KITT_MIN_SEGMENTS; segments <= KITT_MAX_SEGMENTS; segments += 4)
        for (gradient = 0; gradient <= KITT_MAX_GRADIENT; gradient += 100)
        {
            char name[48];

            kitt_default(&p);
            p.segments = segments;
            p.gradient = gradient;
            p.side_ratio = (unsigned)(segments * 7) % 101;
            kitt_normalize(&p);
            snprintf(name, sizeof name, "s%d g%d r%u", segments, gradient, p.side_ratio);
            levels(&p, name);
            p.mirror = 0;
            kitt_normalize(&p);
            strcat(name, " fill");
            levels(&p, name);
            kitt_steps(&p, KITT_LEVEL_MAX / 4, steps);
            CHECK(steps[p.segments + p.segments - 1] > 0 && steps[p.segments] == 0, "%s does not fill from the bottom", name);
            p.mirror = 1;
            kitt_normalize(&p);
            kitt_min_size(&p, &w, &h);
            layout(&p, w, h);
            layout(&p, w + 37, h * 3 + 5);
        }
    kitt_default(&p);
    p.side_ratio = 100;
    kitt_normalize(&p);
    levels(&p, "ratio 100");
    p.side_ratio = 0;
    levels(&p, "ratio 0");

    p.segments = 16;
    kitt_normalize(&p);
    CHECK(p.segments == 17, "even mirrored count not rounded up: %u", p.segments);
    p.segments = 1000;
    p.gradient = 9999;
    kitt_normalize(&p);
    CHECK(p.segments == KITT_MAX_SEGMENTS && p.gradient == KITT_MAX_GRADIENT, "clamp failed");

    kitt_default(&p);
    p.color = 0xC86420;
    p.unlit = 10;
    kitt_palette(&p, colors);
    CHECK(colors[KITT_STEPS - 1] == 0xC86420, "full step %06lx", colors[KITT_STEPS - 1]);
    CHECK(colors[0] == 0x140A03, "unlit step %06lx", colors[0]);
    for (w = 1; w < KITT_STEPS; w++)
        CHECK((colors[w] >> 16) > (colors[w - 1] >> 16), "palette red not increasing");

    printf(failures ? "geometry=fail (%d)\n" : "geometry=pass\n", failures);
    return failures != 0;
}
