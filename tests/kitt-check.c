/* On-target K1 check: reads the rendered pixels back and compares each
   segment with the geometry rules. Prints one line per control and
   "kitt_check=pass" at the end. "snapshot NAME" lines give the host runner
   time to capture the screen. */
#include <stdio.h>
#include <string.h>

#include <cybergraphx/cybergraphics.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <proto/alib.h>
#include <proto/cybergraphics.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "kitt.h"
#include "kitt-geometry.h"

struct Library *MUIMasterBase, *CyberGfxBase;
static struct MUI_CustomClass *kitt_class;
static int failures;
static BOOL snapshots;

#define CHECK(condition, ...) do { if (!(condition)) { failures++; printf("FAIL %d: ", __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)

static void pump(Object *app, int rounds)
{
    ULONG signals = 0;

    while (rounds-- > 0)
    {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&signals);
        Delay(1);
    }
}

static void snapshot(Object *app, const char *name)
{
    if (!snapshots)
        return;
    pump(app, 5);
    printf("snapshot %s\n", name);
    fflush(stdout);
    Delay(100);
}

static ULONG attr(Object *obj, ULONG tag)
{
    IPTR value = 0;

    get(obj, tag, &value);
    return (ULONG)value;
}

static void params_of(Object *obj, struct KittParams *p)
{
    p->segments = attr(obj, MUIA_Kitt_Segments);
    p->side_ratio = attr(obj, MUIA_Kitt_SideRatio);
    p->gradient = attr(obj, MUIA_Kitt_Gradient);
    p->spacing = attr(obj, MUIA_Kitt_Spacing);
    p->column_gap = attr(obj, MUIA_Kitt_ColumnGap);
    p->unlit = attr(obj, MUIA_Kitt_Unlit);
    p->color = attr(obj, MUIA_Kitt_Color);
    p->mirror = attr(obj, MUIA_Kitt_Mirror);
}

static int near(ULONG a, unsigned long b)
{
    int shift;

    for (shift = 0; shift <= 16; shift += 8)
    {
        int d = (int)((a >> shift) & 0xFF) - (int)((b >> shift) & 0xFF);

        if (d < -8 || d > 8)
            return 0;
    }
    return 1;
}

/* Every segment centre shows its step colour; the corners of the area and
   the gaps between columns are background. */
static int verify(Object *obj, const char *what)
{
    struct KittParams p;
    unsigned char steps[KITT_COLUMNS * KITT_MAX_SEGMENTS];
    unsigned long colors[KITT_STEPS];
    struct KittRect r, next;
    struct RastPort *rp = _rp(obj);
    unsigned column, row, bad = 0;
    ULONG pixel;

    params_of(obj, &p);
    kitt_steps(&p, attr(obj, MUIA_Kitt_Level), steps);
    kitt_palette(&p, colors);
    for (column = 0; column < KITT_COLUMNS; column++)
        for (row = 0; row < p.segments; row++)
        {
            if (!kitt_segment_rect(&p, _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj), column, row, &r))
            {
                bad++;
                continue;
            }
            pixel = ReadRGBPixel(rp, (r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2) & 0xFFFFFF;
            if (!near(pixel, colors[steps[column * p.segments + row]]))
            {
                if (bad++ < 3)
                    printf("  %s: column %u row %u step %u expected %06lx got %06lx\n", what, column, row,
                           steps[column * p.segments + row], colors[steps[column * p.segments + row]],
                           (unsigned long)pixel);
            }
            if (column < KITT_COLUMNS - 1 && kitt_segment_rect(&p, _mleft(obj), _mtop(obj), _mwidth(obj),
                                                              _mheight(obj), column + 1, row, &next)
                && next.x0 - r.x1 > 1 && !near(ReadRGBPixel(rp, (r.x1 + next.x0) / 2, r.y0) & 0xFFFFFF, 0))
                bad++;
        }
    if (!near(ReadRGBPixel(rp, _mleft(obj), _mtop(obj)) & 0xFFFFFF, 0)
        || !near(ReadRGBPixel(rp, _mright(obj), _mbottom(obj)) & 0xFFFFFF, 0))
        bad++;
    CHECK(bad == 0, "%s: %u wrong pixels (%dx%d)", what, bad, _mwidth(obj), _mheight(obj));
    return bad == 0;
}

static Object *new_kitt(ULONG tag, ...)
{
    AROS_SLOWSTACKTAGS_PRE_AS(tag, Object *)
    retval = NewObjectA(kitt_class->mcc_Class, NULL, AROS_SLOWSTACKTAGS_ARG(tag));
    AROS_SLOWSTACKTAGS_POST
}

static Object *make_app(Object **window, Object **a, Object **b, BOOL control)
{
    if (control)
    {
        *a = RectangleObject, End;
        *b = RectangleObject, End;
    }
    else
    {
    *a = new_kitt(MUIA_Kitt_Level, 0, TAG_DONE);
    *b = new_kitt(MUIA_Kitt_Segments, 9, MUIA_Kitt_Gradient, 0, MUIA_Kitt_SideRatio, 100,
                  MUIA_Kitt_Color, 0x2060FF, TAG_DONE);
    }
    return ApplicationObject,
        MUIA_Application_Title, (IPTR)"KITT check",
        MUIA_Application_Base, (IPTR)"KITTCHECK",
        SubWindow, (IPTR)(*window = WindowObject,
            MUIA_Window_Title, (IPTR)"KITT check",
            MUIA_Window_LeftEdge, 20,
            MUIA_Window_TopEdge, 40,
            MUIA_Window_Width, 360,
            MUIA_Window_Height, 300,
            WindowContents, (IPTR)HGroup,
                Child, (IPTR)*a,
                Child, (IPTR)*b,
            End,
        End),
    End;
}

static void resize(Object *app, Object *window, Object *obj, int width, int height)
{
    struct Window *w = (struct Window *)(IPTR)attr(window, MUIA_Window_Window);
    int before = _mwidth(obj), i;

    ChangeWindowBox(w, w->LeftEdge, w->TopEdge, width, height);
    for (i = 0; i < 100 && _mwidth(obj) == before; i++)
        pump(app, 1);
    pump(app, 5);
}

int main(int argc, char **argv)
{
    Object *app, *window, *a, *b;
    static const ULONG levels[] = { 0, 655, 9000, 16384, 30000, 40000, 52000, 65535 };
    ULONG count, before;
    struct Window *w;
    int i;

    snapshots = argc > 1 && strcmp(argv[1], "SNAPSHOTS") == 0;
    MUIMasterBase = OpenLibrary("muimaster.library", 0);
    CyberGfxBase = OpenLibrary("cybergraphics.library", 0);
    if (!MUIMasterBase || !CyberGfxBase || !(kitt_class = Kitt_CreateClass()))
    {
        printf("kitt_check=fail (setup)\n");
        return 20;
    }
    app = make_app(&window, &a, &b, FALSE);
    CHECK(app != NULL, "application not created");
    if (!app)
        goto out;
    set(window, MUIA_Window_Open, TRUE);
    CHECK(attr(window, MUIA_Window_Open), "window did not open");
    pump(app, 20);
    w = (struct Window *)(IPTR)attr(window, MUIA_Window_Window);
    printf("screen depth %d, window %dx%d, kitt %dx%d\n",
           (int)GetBitMapAttr(w->RPort->BitMap, BMA_DEPTH), w->Width, w->Height, _mwidth(a), _mheight(a));

    for (i = 0; i < (int)(sizeof levels / sizeof levels[0]); i++)
    {
        char what[32];

        set(a, MUIA_Kitt_Level, levels[i]);
        set(b, MUIA_Kitt_Level, KITT_LEVEL_MAX - levels[i]);
        snprintf(what, sizeof what, "level %lu", (unsigned long)levels[i]);
        verify(a, what);
        verify(b, what);
    }
    printf("levels=done\n");
    set(a, MUIA_Kitt_Level, 52000);
    set(b, MUIA_Kitt_Level, 40000);
    snapshot(app, "default-graded-and-binary");

    count = attr(a, MUIA_Kitt_Redraws);
    before = attr(b, MUIA_Kitt_Redraws);
    set(a, MUIA_Kitt_Level, 52000);
    CHECK(attr(a, MUIA_Kitt_Redraws) == count, "same level redrew %lu segments",
          (unsigned long)(attr(a, MUIA_Kitt_Redraws) - count));
    set(a, MUIA_Kitt_Level, 53000);
    CHECK(attr(a, MUIA_Kitt_Redraws) - count < 3 * attr(a, MUIA_Kitt_Segments),
          "small change redrew %lu segments", (unsigned long)(attr(a, MUIA_Kitt_Redraws) - count));
    CHECK(attr(b, MUIA_Kitt_Redraws) == before, "changing one instance redrew the other");
    verify(a, "partial update");
    verify(b, "independent instance");
    printf("updates=done (%lu segments for a small change)\n", (unsigned long)(attr(a, MUIA_Kitt_Redraws) - count));

    set(a, MUIA_Kitt_Level, KITT_LEVEL_MAX);
    DoMethod(a, MUIM_Kitt_Reset);
    CHECK(attr(a, MUIA_Kitt_Level) == 0, "reset left level %lu", (unsigned long)attr(a, MUIA_Kitt_Level));
    verify(a, "reset without event processing");
    printf("reset=done\n");

    set(a, MUIA_Kitt_Level, 50000);
    resize(app, window, a, 640, 480);
    verify(a, "resized larger");
    verify(b, "resized larger");
    snapshot(app, "resized-larger");
    resize(app, window, a, 1, 1);
    verify(a, "resized to minimum");
    verify(b, "resized to minimum");
    snapshot(app, "resized-minimum");
    printf("resize=done (minimum %dx%d)\n", _mwidth(a), _mheight(a));
    resize(app, window, a, 360, 300);

    SetAttrs(a, MUIA_Kitt_Segments, 8, MUIA_Kitt_Gradient, 0, MUIA_Kitt_SideRatio, 100, MUIA_Kitt_Mirror, FALSE,
             MUIA_Kitt_Color, 0x00FF40, MUIA_Kitt_Spacing, 50, MUIA_Kitt_ColumnGap, 100, MUIA_Kitt_Unlit, 30, TAG_DONE);
    CHECK(attr(a, MUIA_Kitt_Segments) == 8, "directional mode changed the segment count");
    verify(a, "parameters changed");
    snapshot(app, "parameters-directional");
    SetAttrs(a, MUIA_Kitt_Segments, 16, MUIA_Kitt_Mirror, TRUE, TAG_DONE);
    CHECK(attr(a, MUIA_Kitt_Segments) == 17, "mirrored count %lu", (unsigned long)attr(a, MUIA_Kitt_Segments));
    verify(a, "mirrored again");
    SetAttrs(a, MUIA_Kitt_Segments, 15, MUIA_Kitt_Gradient, 150, MUIA_Kitt_SideRatio, 60, MUIA_Kitt_Spacing, 25,
             MUIA_Kitt_ColumnGap, 45, MUIA_Kitt_Unlit, 10, MUIA_Kitt_Color, 0xFF1000, TAG_DONE);
    printf("parameters=done\n");

    set(a, MUIA_ShowMe, FALSE);
    pump(app, 5);
    count = attr(a, MUIA_Kitt_Redraws);
    set(a, MUIA_Kitt_Level, 30000);
    CHECK(attr(a, MUIA_Kitt_Redraws) == count, "hidden instance drew");
    set(a, MUIA_ShowMe, TRUE);
    pump(app, 10);
    verify(a, "shown after a hidden change");
    printf("hide_show=done\n");

    set(window, MUIA_Window_Open, FALSE);
    set(a, MUIA_Kitt_Level, 20000);
    set(window, MUIA_Window_Open, TRUE);
    pump(app, 20);
    verify(a, "reopened");
    verify(b, "reopened");
    printf("reopen=done\n");
    set(window, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);

    /* Creation, open, close and disposal. Plain rectangles in the same
       window measure what Zune and Intuition keep on their own; the KITT
       cycles must not lose more than that. The first cycle of each kind
       warms caches and is not counted. */
    {
        LONG delta[2];
        int kind;

        for (kind = 0; kind < 2; kind++)
        {
            for (i = 0; i < 41; i++)
            {
                if (i == 1)
                    before = AvailMem(MEMF_ANY);
                app = make_app(&window, &a, &b, kind == 0);
                if (!app)
                {
                    CHECK(0, "cycle %d: no application", i);
                    break;
                }
                set(window, MUIA_Window_Open, TRUE);
                if (kind == 1)
                    set(a, MUIA_Kitt_Level, 40000);
                pump(app, 2);
                set(window, MUIA_Window_Open, FALSE);
                MUI_DisposeObject(app);
            }
            delta[kind] = (LONG)before - (LONG)AvailMem(MEMF_ANY);
        }
        printf("cycles=done (40 cycles: rectangles %ld bytes, kitt %ld bytes)\n", (long)delta[0], (long)delta[1]);
        CHECK(delta[1] - delta[0] < 2048, "KITT cycles lost %ld bytes more than the control",
              (long)(delta[1] - delta[0]));
    }

out:
    Kitt_DeleteClass(kitt_class);
    CloseLibrary(CyberGfxBase);
    CloseLibrary(MUIMasterBase);
    printf(failures ? "kitt_check=fail (%d)\n" : "kitt_check=pass\n", failures);
    return failures ? 20 : 0;
}
