/* KITT K1 demo: one modulator driven by a slider or by a deterministic
   synthetic envelope, with live presentation parameters. No audio or AI.
   Usage: kitt-demo [SWEEP] [SECONDS=n] [SNAPSHOTS] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libraries/mui.h>
#include <proto/alib.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "kitt.h"
#include "kitt-geometry.h"

#define TICK_MS 40
#define ID_SWEEP 1
#define ID_RESET 2

/* Synthetic speech-like envelope: syllables of rising and falling amplitude
   separated by short pauses, repeating every 64 ticks. Deterministic. */
static const unsigned short envelope[64] = {
        0,  9000, 26000, 41000, 52000, 47000, 33000, 18000,  6000,     0,
     3000, 21000, 44000, 61000, 65535, 58000, 40000, 22000,  9000,  2000,
        0,     0, 12000, 30000, 36000, 31000, 24000, 30000, 38000, 29000,
    14000,  4000,     0,     0,     0, 15000, 39000, 55000, 63000, 59000,
    50000, 43000, 37000, 28000, 17000,  8000,  2000,     0, 20000, 34000,
    27000, 12000,  3000,     0,     0,     0,     0,     0,     0,     0,
        0,     0,     0,     0
};

static Object *slider(const char *label, LONG min, LONG max, LONG value, Object **out)
{
    (void)label;
    *out = SliderObject, MUIA_Numeric_Min, min, MUIA_Numeric_Max, max, MUIA_Numeric_Value, value, End;
    return *out;
}

int main(int argc, char **argv)
{
    struct MUI_CustomClass *mcc;
    Object *app, *window, *kitt, *level, *segments, *gradient, *side, *spacing, *unlit, *mirror, *sweep, *reset;
    BOOL running, autosweep = FALSE, snapshots = FALSE;
    ULONG signals = 0, phase = 0, ticks = 0, limit = 0;
    LONG id;
    int i;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "SWEEP") == 0)
            autosweep = TRUE;
        else if (strcmp(argv[i], "SNAPSHOTS") == 0)
            snapshots = TRUE;
        else if (strncmp(argv[i], "SECONDS=", 8) == 0)
            limit = (ULONG)atoi(argv[i] + 8) * 1000 / TICK_MS;
    }
    if (!(mcc = Kitt_CreateClass()))
        return 20;
    kitt = NewObject(mcc->mcc_Class, NULL, TAG_DONE);
    app = ApplicationObject,
        MUIA_Application_Title, (IPTR)"KITT demo",
        MUIA_Application_Base, (IPTR)"KITTDEMO",
        MUIA_Application_Description, (IPTR)"KITT voice modulator (K1)",
        SubWindow, (IPTR)(window = WindowObject,
            MUIA_Window_Title, (IPTR)"KITT",
            MUIA_Window_ID, MAKE_ID('K','I','T','T'),
            MUIA_Window_Width, 560,
            MUIA_Window_Height, 320,
            WindowContents, (IPTR)HGroup,
                Child, (IPTR)kitt,
                Child, (IPTR)ColGroup(2),
                    MUIA_Weight, 150,
                    Child, (IPTR)Label("Level"), Child, (IPTR)slider("Level", 0, KITT_LEVEL_MAX, 0, &level),
                    Child, (IPTR)Label("Segments"), Child, (IPTR)slider("Segments", 3, 31, 15, &segments),
                    Child, (IPTR)Label("Gradient"), Child, (IPTR)slider("Gradient", 0, KITT_MAX_GRADIENT, 150, &gradient),
                    Child, (IPTR)Label("Side"), Child, (IPTR)slider("Side", 0, 100, 60, &side),
                    Child, (IPTR)Label("Spacing"), Child, (IPTR)slider("Spacing", 0, 80, 25, &spacing),
                    Child, (IPTR)Label("Unlit"), Child, (IPTR)slider("Unlit", 0, 100, 10, &unlit),
                    Child, (IPTR)Label("Mirror"), Child, (IPTR)(mirror = MUI_MakeObject(MUIO_Checkmark, NULL)),
                    Child, (IPTR)(sweep = SimpleButton("_Sweep")),
                    Child, (IPTR)(reset = SimpleButton("_Reset")),
                End,
            End,
        End),
    End;
    if (!app)
    {
        printf("kitt_demo=fail (application)\n");
        Kitt_DeleteClass(mcc);
        return 20;
    }
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2,
             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(level, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Level, MUIV_TriggerValue);
    DoMethod(segments, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Segments, MUIV_TriggerValue);
    DoMethod(gradient, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Gradient, MUIV_TriggerValue);
    DoMethod(side, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_SideRatio, MUIV_TriggerValue);
    DoMethod(spacing, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Spacing, MUIV_TriggerValue);
    DoMethod(unlit, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Unlit, MUIV_TriggerValue);
    DoMethod(mirror, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, (IPTR)kitt, 3, MUIM_Set, MUIA_Kitt_Mirror, MUIV_TriggerValue);
    DoMethod(sweep, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_SWEEP);
    DoMethod(reset, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_RESET);

    set(mirror, MUIA_Selected, TRUE);
    set(window, MUIA_Window_Open, TRUE);
    if (!autosweep && limit == 0)
        printf("kitt_demo: close the window to quit\n");
    running = autosweep;
    for (;;)
    {
        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&signals);
        if (id == (LONG)MUIV_Application_ReturnID_Quit)
            break;
        if (id == ID_SWEEP)
        {
            running = !running;
            phase = 0;
            if (!running)
                DoMethod(kitt, MUIM_Kitt_Reset);
        }
        else if (id == ID_RESET)
        {
            running = FALSE;
            DoMethod(kitt, MUIM_Kitt_Reset);
        }
        if (running || limit)
        {
            /* The application paces the synthetic envelope; the class has no timer. */
            Delay(TICK_MS / 20);
            if (running)
            {
                set(kitt, MUIA_Kitt_Level, envelope[phase % 64]);
                /* Hold on a few envelope points so a test runner can capture them. */
                if (snapshots && (phase == 4 || phase == 14 || phase == 28 || phase == 44))
                {
                    printf("snapshot sweep-%02lu\n", (unsigned long)phase);
                    fflush(stdout);
                    Delay(100);
                }
                phase++;
            }
            if (limit && ++ticks >= limit)
                break;
        }
        else if (signals)
        {
            signals = Wait(signals | SIGBREAKF_CTRL_C);
            if (signals & SIGBREAKF_CTRL_C)
                break;
        }
    }
    set(window, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);
    Kitt_DeleteClass(mcc);
    printf("kitt_demo=pass\n");
    return 0;
}
