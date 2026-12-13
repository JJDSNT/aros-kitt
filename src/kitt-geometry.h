/* KITT presentation geometry: pure integer code, no AROS dependency, so the
   same rules run in the Zune class and in a host test. Provisional: names,
   ranges and units may change until the class ABI is settled. */
#ifndef KITT_GEOMETRY_H
#define KITT_GEOMETRY_H

#define KITT_COLUMNS 3
#define KITT_STEPS 6              /* 0 = unlit residual ... KITT_STEPS-1 = full */
#define KITT_MIN_SEGMENTS 3
#define KITT_MAX_SEGMENTS 63
#define KITT_LEVEL_MAX 65535
#define KITT_MAX_GRADIENT 400     /* percent of one segment pitch */

struct KittParams
{
    unsigned segments;    /* per column; mirrored mode uses an odd count */
    unsigned side_ratio;  /* side excursion, percent of the centre column */
    unsigned gradient;    /* spatial transition width, percent of a segment; 0 = binary */
    unsigned spacing;     /* gap between segments, percent of the pitch, 0..80 */
    unsigned column_gap;  /* gap between columns, percent of a column width, 0..200 */
    unsigned unlit;       /* unlit brightness, percent of the colour, 0..100 */
    unsigned long color;  /* 0xRRGGBB */
    int mirror;           /* 1 = symmetric around the centreline, 0 = fill from bottom */
};

struct KittRect
{
    int x0, y0, x1, y1;   /* inclusive */
};

void kitt_default(struct KittParams *params);
/* Clamp every field to its range; mirrored mode rounds an even count up. */
void kitt_normalize(struct KittParams *params);
/* Intensity step of each segment, column-major, row 0 at the top:
   steps[column * segments + row]. level is 0..KITT_LEVEL_MAX. */
void kitt_steps(const struct KittParams *params, unsigned level, unsigned char *steps);
/* Pixel box of one segment inside a width x height area at left/top.
   Returns 0 when the area is too small to show the segment. */
int kitt_segment_rect(const struct KittParams *params, int left, int top, int width, int height,
                      unsigned column, unsigned row, struct KittRect *rect);
/* Smallest area in which every segment has at least one pixel. */
void kitt_min_size(const struct KittParams *params, int *width, int *height);
/* 0xRRGGBB of every step, from the unlit residual to the full colour. */
void kitt_palette(const struct KittParams *params, unsigned long colors[KITT_STEPS]);

#endif
