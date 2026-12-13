#include "kitt-geometry.h"

static unsigned clamp(unsigned value, unsigned low, unsigned high)
{
    return value < low ? low : value > high ? high : value;
}

void kitt_default(struct KittParams *params)
{
    params->segments = 15;
    params->side_ratio = 60;
    params->gradient = 150;
    params->spacing = 25;
    params->column_gap = 45;
    params->unlit = 10;
    params->color = 0xFF1000;
    params->mirror = 1;
}

void kitt_normalize(struct KittParams *params)
{
    params->segments = clamp(params->segments, KITT_MIN_SEGMENTS, KITT_MAX_SEGMENTS);
    if (params->mirror && !(params->segments & 1))
        params->segments++;
    params->side_ratio = clamp(params->side_ratio, 0, 100);
    params->gradient = clamp(params->gradient, 0, KITT_MAX_GRADIENT);
    params->spacing = clamp(params->spacing, 0, 80);
    params->column_gap = clamp(params->column_gap, 0, 200);
    params->unlit = clamp(params->unlit, 0, 100);
    params->color &= 0xFFFFFF;
    params->mirror = params->mirror != 0;
}

/* Distances are in hundredths of a segment. Segment k (k = 0 at the centre,
   or at the bottom without mirroring) starts at k * 100. The lit extent h
   grows linearly with the level; at the full level of the centre column the
   farthest segment is fully lit. A segment inside the extent by x units is
   full when x reaches the gradient width and graded below it. */
static unsigned char step_at(unsigned long extent, unsigned k, unsigned gradient)
{
    unsigned long start = (unsigned long)k * 100;
    unsigned long inside;

    if (extent <= start)
        return 0;
    inside = extent - start;
    if (gradient == 0 || inside >= gradient)
        return KITT_STEPS - 1;
    return (unsigned char)(1 + inside * (KITT_STEPS - 2) / gradient);
}

void kitt_steps(const struct KittParams *params, unsigned level, unsigned char *steps)
{
    unsigned segments = params->segments;
    unsigned half = segments / 2;
    unsigned positions = params->mirror ? half + 1 : segments;
    unsigned long full = (unsigned long)(positions - 1) * 100
        + (params->gradient > 100 ? params->gradient : 100);
    unsigned column, row;

    if (level > KITT_LEVEL_MAX)
        level = KITT_LEVEL_MAX;
    for (column = 0; column < KITT_COLUMNS; column++)
    {
        unsigned ratio = column == 1 ? 100 : params->side_ratio;
        /* full * 65535 * 100 fits in 32 bits for every allowed full. */
        unsigned long extent = full * level / KITT_LEVEL_MAX * ratio / 100;

        for (row = 0; row < segments; row++)
        {
            unsigned k = params->mirror ? (row > half ? row - half : half - row)
                                        : segments - 1 - row;
            steps[column * segments + row] = step_at(extent, k, params->gradient);
        }
    }
}

/* Columns of equal width separated by column_gap percent of a column, the
   group centred; rows of equal pitch with spacing percent of it left dark. */
int kitt_segment_rect(const struct KittParams *params, int left, int top, int width, int height,
                      unsigned column, unsigned row, struct KittRect *rect)
{
    long column_width = (long)width * 100 / (KITT_COLUMNS * 100 + 2 * (long)params->column_gap);
    long gap = column_width * params->column_gap / 100;
    long pitch = height / (long)params->segments;
    long gap_rows = pitch * params->spacing / 100;
    long used_width = KITT_COLUMNS * column_width + 2 * gap;
    long x, y;

    if (column >= KITT_COLUMNS || row >= params->segments || column_width < 1 || pitch < 1)
        return 0;
    if (pitch - gap_rows < 1)
        gap_rows = pitch - 1;
    x = left + (width - used_width) / 2 + (long)column * (column_width + gap);
    y = top + (height - pitch * (long)params->segments) / 2 + (long)row * pitch + gap_rows / 2;
    rect->x0 = (int)x;
    rect->x1 = (int)(x + column_width - 1);
    rect->y0 = (int)y;
    rect->y1 = (int)(y + pitch - gap_rows - 1);
    return 1;
}

void kitt_min_size(const struct KittParams *params, int *width, int *height)
{
    long column_width = 3;

    *width = (int)(KITT_COLUMNS * column_width + 2 * ((column_width * params->column_gap + 99) / 100) + 1);
    *height = (int)params->segments * 2;
}

void kitt_palette(const struct KittParams *params, unsigned long colors[KITT_STEPS])
{
    unsigned step, shift;

    for (step = 0; step < KITT_STEPS; step++)
    {
        unsigned long rgb = 0;

        for (shift = 0; shift <= 16; shift += 8)
        {
            unsigned long full = (params->color >> shift) & 0xFF;
            unsigned long low = full * params->unlit / 100;

            rgb |= (low + (full - low) * step / (KITT_STEPS - 1)) << shift;
        }
        colors[step] = rgb;
    }
}
