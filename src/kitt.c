/* KITT voice modulator: Zune Area subclass. All calls in the owning
   application task. The class neither opens audio nor reads the microphone;
   the consumer supplies a normalized level. */
#include <string.h>

#include <graphics/gfxmacros.h>
#include <graphics/view.h>
#include <intuition/screens.h>
#include <libraries/mui.h>
#include <proto/alib.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <proto/utility.h>

#include "kitt.h"
#include "kitt-geometry.h"

#define PEN_BACKGROUND KITT_STEPS
#define PENS (KITT_STEPS + 1)

struct KittData
{
    struct KittParams params;
    ULONG level;
    LONG pens[PENS];
    BOOL have_pens;
    /* What is on screen: valid only while drawn is TRUE. */
    BOOL drawn;
    struct KittRect box;
    unsigned char shown[KITT_COLUMNS * KITT_MAX_SEGMENTS];
    unsigned char next[KITT_COLUMNS * KITT_MAX_SEGMENTS];
    ULONG redraws;
};

static ULONG channel(unsigned long rgb, int shift)
{
    return ((rgb >> shift) & 0xFF) * 0x01010101UL;
}

static void release_pens(Object *obj, struct KittData *data)
{
    struct ColorMap *map = _screen(obj)->ViewPort.ColorMap;
    int i;

    if (!data->have_pens)
        return;
    for (i = 0; i < PENS; i++)
        if (data->pens[i] != -1)
            ReleasePen(map, data->pens[i]);
    data->have_pens = FALSE;
}

/* With OBP_FailIfBad FALSE a pen is always returned: the closest available
   colour on a limited palette. -1 is still handled, as the darkest step. */
static void obtain_pens(Object *obj, struct KittData *data)
{
    struct ColorMap *map = _screen(obj)->ViewPort.ColorMap;
    unsigned long colors[KITT_STEPS];
    int i;

    kitt_palette(&data->params, colors);
    for (i = 0; i < PENS; i++)
    {
        unsigned long rgb = i == PEN_BACKGROUND ? 0 : colors[i];

        data->pens[i] = ObtainBestPen(map, channel(rgb, 16), channel(rgb, 8), channel(rgb, 0),
                                      OBP_Precision, PRECISION_IMAGE, OBP_FailIfBad, FALSE, TAG_DONE);
    }
    data->have_pens = TRUE;
}

static LONG pen(struct KittData *data, int index, Object *obj)
{
    if (data->pens[index] != -1)
        return data->pens[index];
    return _dri(obj)->dri_Pens[index == PEN_BACKGROUND ? BLOCKPEN : SHADOWPEN];
}

/* Apply attributes; returns 1 when the look changed, 2 when the pens must change too. */
static int set_attributes(struct KittData *data, struct TagItem *tags)
{
    struct TagItem *state = tags, *tag;
    struct KittParams before = data->params;
    int changed = 0;

    while ((tag = NextTagItem(&state)))
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Kitt_Level:
            data->level = tag->ti_Data > KITT_LEVEL_MAX ? KITT_LEVEL_MAX : tag->ti_Data;
            break;
        case MUIA_Kitt_Color: data->params.color = tag->ti_Data; break;
        case MUIA_Kitt_Segments: data->params.segments = tag->ti_Data; break;
        case MUIA_Kitt_SideRatio: data->params.side_ratio = tag->ti_Data; break;
        case MUIA_Kitt_Gradient: data->params.gradient = tag->ti_Data; break;
        case MUIA_Kitt_Spacing: data->params.spacing = tag->ti_Data; break;
        case MUIA_Kitt_ColumnGap: data->params.column_gap = tag->ti_Data; break;
        case MUIA_Kitt_Unlit: data->params.unlit = tag->ti_Data; break;
        case MUIA_Kitt_Mirror: data->params.mirror = tag->ti_Data != 0; break;
        }
    }
    kitt_normalize(&data->params);
    if (memcmp(&before, &data->params, sizeof before) != 0)
        changed = 1;
    if (before.color != data->params.color || before.unlit != data->params.unlit)
        changed = 2;
    return changed;
}

static IPTR kitt_new(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct KittData *data;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL, MUIA_FillArea, FALSE, TAG_MORE, (IPTR)msg->ops_AttrList);
    if (!obj)
        return 0;
    data = INST_DATA(cl, obj);
    memset(data, 0, sizeof *data);
    kitt_default(&data->params);
    set_attributes(data, msg->ops_AttrList);
    return (IPTR)obj;
}

static IPTR kitt_set(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct KittData *data = INST_DATA(cl, obj);
    ULONG level = data->level;
    int changed = set_attributes(data, msg->ops_AttrList);

    if (changed == 2 && data->have_pens)
    {
        release_pens(obj, data);
        obtain_pens(obj, data);
    }
    if (changed)
    {
        data->drawn = FALSE;
        MUI_Redraw(obj, MADF_DRAWOBJECT);
    }
    else if (level != data->level)
        MUI_Redraw(obj, MADF_DRAWUPDATE);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

static IPTR kitt_get(struct IClass *cl, Object *obj, struct opGet *msg)
{
    struct KittData *data = INST_DATA(cl, obj);
    IPTR *store = msg->opg_Storage;

    switch (msg->opg_AttrID)
    {
    case MUIA_Kitt_Level: *store = data->level; return TRUE;
    case MUIA_Kitt_Color: *store = data->params.color; return TRUE;
    case MUIA_Kitt_Segments: *store = data->params.segments; return TRUE;
    case MUIA_Kitt_SideRatio: *store = data->params.side_ratio; return TRUE;
    case MUIA_Kitt_Gradient: *store = data->params.gradient; return TRUE;
    case MUIA_Kitt_Spacing: *store = data->params.spacing; return TRUE;
    case MUIA_Kitt_ColumnGap: *store = data->params.column_gap; return TRUE;
    case MUIA_Kitt_Unlit: *store = data->params.unlit; return TRUE;
    case MUIA_Kitt_Mirror: *store = data->params.mirror; return TRUE;
    case MUIA_Kitt_Redraws: *store = data->redraws; return TRUE;
    }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

static IPTR kitt_setup(struct IClass *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct KittData *data = INST_DATA(cl, obj);

    if (!DoSuperMethodA(cl, obj, (Msg)msg))
        return FALSE;
    obtain_pens(obj, data);
    data->drawn = FALSE;
    return TRUE;
}

static IPTR kitt_cleanup(struct IClass *cl, Object *obj, Msg msg)
{
    struct KittData *data = INST_DATA(cl, obj);

    release_pens(obj, data);
    data->drawn = FALSE;
    return DoSuperMethodA(cl, obj, msg);
}

static IPTR kitt_hide(struct IClass *cl, Object *obj, Msg msg)
{
    struct KittData *data = INST_DATA(cl, obj);

    data->drawn = FALSE;
    return DoSuperMethodA(cl, obj, msg);
}

static IPTR kitt_askminmax(struct IClass *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct KittData *data = INST_DATA(cl, obj);
    int width, height;

    DoSuperMethodA(cl, obj, (Msg)msg);
    kitt_min_size(&data->params, &width, &height);
    msg->MinMaxInfo->MinWidth += width;
    msg->MinMaxInfo->MinHeight += height;
    msg->MinMaxInfo->DefWidth += width * 4 > 72 ? width * 4 : 72;
    msg->MinMaxInfo->DefHeight += height * 3 > 120 ? height * 3 : 120;
    msg->MinMaxInfo->MaxWidth += MUI_MAXMAX;
    msg->MinMaxInfo->MaxHeight += MUI_MAXMAX;
    return 0;
}

static void draw_segment(Object *obj, struct KittData *data, unsigned column, unsigned row, int step)
{
    struct KittRect rect;

    if (!kitt_segment_rect(&data->params, _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj),
                           column, row, &rect))
        return;
    SetAPen(_rp(obj), pen(data, step, obj));
    RectFill(_rp(obj), rect.x0, rect.y0, rect.x1, rect.y1);
    data->redraws++;
}

static IPTR kitt_draw(struct IClass *cl, Object *obj, struct MUIP_Draw *msg)
{
    struct KittData *data = INST_DATA(cl, obj);
    unsigned segments = data->params.segments, column, row;
    struct KittRect box;
    BOOL full;

    DoSuperMethodA(cl, obj, (Msg)msg);
    if (!(msg->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)) || !data->have_pens)
        return 0;
    if (_mwidth(obj) <= 0 || _mheight(obj) <= 0)
        return 0;
    box.x0 = _mleft(obj);
    box.y0 = _mtop(obj);
    box.x1 = _mright(obj);
    box.y1 = _mbottom(obj);
    full = (msg->flags & MADF_DRAWOBJECT) || !data->drawn || memcmp(&box, &data->box, sizeof box) != 0;
    kitt_steps(&data->params, data->level, data->next);
    if (full)
    {
        SetAPen(_rp(obj), pen(data, PEN_BACKGROUND, obj));
        RectFill(_rp(obj), box.x0, box.y0, box.x1, box.y1);
    }
    for (column = 0; column < KITT_COLUMNS; column++)
        for (row = 0; row < segments; row++)
        {
            unsigned index = column * segments + row;

            if (full || data->next[index] != data->shown[index])
                draw_segment(obj, data, column, row, data->next[index]);
        }
    memcpy(data->shown, data->next, KITT_COLUMNS * segments);
    data->box = box;
    data->drawn = TRUE;
    return 0;
}

static IPTR kitt_reset(struct IClass *cl, Object *obj)
{
    struct KittData *data = INST_DATA(cl, obj);

    data->level = 0;
    MUI_Redraw(obj, MADF_DRAWUPDATE);
    return 0;
}

BOOPSI_DISPATCHER(IPTR, kitt_dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW: return kitt_new(cl, obj, (struct opSet *)msg);
    case OM_SET: return kitt_set(cl, obj, (struct opSet *)msg);
    case OM_GET: return kitt_get(cl, obj, (struct opGet *)msg);
    case MUIM_Setup: return kitt_setup(cl, obj, (struct MUIP_Setup *)msg);
    case MUIM_Cleanup: return kitt_cleanup(cl, obj, msg);
    case MUIM_Hide: return kitt_hide(cl, obj, msg);
    case MUIM_AskMinMax: return kitt_askminmax(cl, obj, (struct MUIP_AskMinMax *)msg);
    case MUIM_Draw: return kitt_draw(cl, obj, (struct MUIP_Draw *)msg);
    case MUIM_Kitt_Reset: return kitt_reset(cl, obj);
    }
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

struct MUI_CustomClass *Kitt_CreateClass(void)
{
    return MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct KittData), kitt_dispatcher);
}

void Kitt_DeleteClass(struct MUI_CustomClass *mcc)
{
    if (mcc)
        MUI_DeleteCustomClass(mcc);
}
