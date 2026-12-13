/* KITTY v0: Workbench voice assistant on the aros-inference voice worker
   (roadmap K3 seed; inference voice roadmap step 4).
   The worker owns the model, history and audio; KITTY owns the window and
   sends commands. The KITT display shows only the reply's own voice: the
   worker sends the playback envelope before playing, and KITTY maps the
   time since the PLAYING state to it (K2). It is dark otherwise.

   KITTY MODEL/A,SPEAK/S,SAY/K,LISTEN/S,REPLAY/K,QUIT/S,SNAPSHOTS/S,LATENCY/K/N,HANDSFREE/S
     SPEAK      speak replies (otherwise text only, ChatML)
     SAY        (one or more) send this text turn when the worker is ready
     LISTEN     start a listen turn when the worker is ready
     REPLAY     PCM file used instead of the microphone in listen turns
     QUIT       quit after the scripted turn ends (tests)
     SNAPSHOTS  print "snapshot NAME" at each state and hold briefly (tests)
     LATENCY    ms between the PLAYING state and audible output (default 0)
     HANDSFREE  start in hands-free mode (needs SPEAK): the worker waits for
                the wake word, takes the turn after it and keeps listening
                for follow-up turns; the Hands-free button toggles it */
#include <stdio.h>
#include <string.h>

#include <dos/dos.h>
#include <dos/rdargs.h>
#include <devices/timer.h>
#include <libraries/mui.h>
#include <proto/alib.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <proto/timer.h>
#include <proto/codesets.h>
#include <libraries/codesets.h>

#include "kitt.h"
#include "kitt-geometry.h"
#include "voice-client.h"

#define TRANSCRIPT_MAX 16384
#define FRAME_MS 40

struct Device *TimerBase;
struct Library *CodesetsBase;
static struct codeset *system_codeset;

/* The worker and the model speak UTF-8; AROS text, fonts and keyboard use the
   user's 8-bit charset. KITTY converts at its own boundary, through
   codesets.library when present, otherwise as ISO-8859-1. Characters the
   charset lacks are mapped to a near equivalent or a substitute. */
static void to_display(const char *utf8, char *out, size_t size)
{
    size_t used = 0;

    if (!size)
        return;
    if (CodesetsBase && system_codeset)
    {
        STRPTR text = CodesetsUTF8ToStr(CSA_Source, (IPTR)utf8, CSA_DestCodeset, (IPTR)system_codeset,
                                        CSA_MapForeignChars, TRUE, TAG_DONE);
        if (text)
        {
            snprintf(out, size, "%s", (char *)text);
            CodesetsFreeA(text, NULL);
            return;
        }
    }
    while (*utf8 && used + 1 < size)
    {
        unsigned char c = (unsigned char)*utf8;

        if (c < 0x80)
            out[used++] = (char)c, utf8++;
        else if ((c == 0xC2 || c == 0xC3) && ((unsigned char)utf8[1] & 0xC0) == 0x80)
            out[used++] = (char)(((c & 0x03) << 6) | ((unsigned char)utf8[1] & 0x3F)), utf8 += 2;
        else
        {
            out[used++] = '?';
            utf8++;
            while (((unsigned char)*utf8 & 0xC0) == 0x80)
                utf8++;
        }
    }
    out[used] = 0;
}

static int valid_utf8_with_high_bytes(const unsigned char *s)
{
    int high = 0;

    while (*s)
    {
        int extra = *s < 0x80 ? 0 : (*s & 0xE0) == 0xC0 ? 1 : (*s & 0xF0) == 0xE0 ? 2 : (*s & 0xF8) == 0xF0 ? 3 : -1;

        if (extra < 0 || (extra == 1 && *s < 0xC2))
            return 0;
        high |= extra > 0;
        for (s++; extra > 0; extra--, s++)
            if ((*s & 0xC0) != 0x80)
                return 0;
    }
    return high;
}

/* Text typed in the window is in the system charset. Text given on the
   command line may already be UTF-8 (scripts written on a UTF-8 host): a
   string that is valid UTF-8 with non-ASCII sequences is kept as it is;
   8-bit text in a Latin charset is practically never valid UTF-8. */
static void to_utf8(const char *local, char *out, size_t size)
{
    size_t used = 0;

    if (!size)
        return;
    if (valid_utf8_with_high_bytes((const unsigned char *)local))
    {
        snprintf(out, size, "%s", local);
        return;
    }
    if (CodesetsBase && system_codeset)
    {
        UTF8 *text = CodesetsUTF8Create(CSA_Source, (IPTR)local, CSA_SourceCodeset, (IPTR)system_codeset, TAG_DONE);
        if (text)
        {
            snprintf(out, size, "%s", (char *)text);
            CodesetsFreeA(text, NULL);
            return;
        }
    }
    for (; *local && used + 2 < size; local++)
    {
        unsigned char c = (unsigned char)*local;

        if (c < 0x80)
            out[used++] = (char)c;
        else
        {
            out[used++] = (char)(0xC0 | (c >> 6));
            out[used++] = (char)(0x80 | (c & 0x3F));
        }
    }
    out[used] = 0;
}

enum { ID_SEND = 1, ID_TALK, ID_STOP, ID_RESET, ID_HANDS };

struct Kitty
{
    struct VoiceClient client;
    Object *app, *window, *kitt, *state, *transcript, *input, *send, *talk, *stop, *reset, *hands;
    BOOL ready, busy, quitting, worker_gone, snapshots, exit_seen, spoken, handsfree;
    ULONG generation;
    LONG exit_status, exit_expunged;
    const char *replay;
    char text[TRANSCRIPT_MAX];
    int turns;
    /* Playback display */
    struct MsgPort *timer_port;
    struct timerequest *timer;
    BOOL timer_open, timer_pending, playing;
    struct timeval play_start;
    /* Playback envelope from the start of the current audio timeline. The
       worker streams it in pieces; windows already heard are dropped when
       the buffer fills (envelope_base counts them). */
    unsigned char envelope[4 * VOICE_TEXT];
    ULONG envelope_length, envelope_base, envelope_ms, envelope_peak, frames, envelope_pieces;
    LONG latency_ms;
    char error_log[64];
    /* Scripted turns (tests): texts from SAY, then a listen turn. */
    STRPTR *script;
    BOOL script_listen, script_quit, scripted;
};

static void snapshot(struct Kitty *k, const char *name);
static void show_state(struct Kitty *k, const char *state);

static void arm_timer(struct Kitty *k)
{
    if (!k->timer_open || k->timer_pending)
        return;
    k->timer->tr_node.io_Command = TR_ADDREQUEST;
    k->timer->tr_time.tv_secs = 0;
    k->timer->tr_time.tv_micro = FRAME_MS * 1000;
    SendIO(&k->timer->tr_node);
    k->timer_pending = TRUE;
}

static void stop_playback(struct Kitty *k)
{
    if (k->timer_pending)
    {
        if (!CheckIO(&k->timer->tr_node))
            AbortIO(&k->timer->tr_node);
        WaitIO(&k->timer->tr_node);
        k->timer_pending = FALSE;
    }
    if (k->playing)
    {
        printf("display_frames=%lu\n", (unsigned long)k->frames);
        fflush(stdout);
    }
    k->playing = FALSE;
    DoMethod(k->kitt, MUIM_Kitt_Reset);
}

/* Level for the time since the PLAYING state, normalized to the reply's peak. */
static void playback_frame(struct Kitty *k)
{
    struct timeval now;
    LONG elapsed;
    ULONG index, level = 0;

    WaitIO(&k->timer->tr_node);
    k->timer_pending = FALSE;
    if (!k->playing)
        return;
    GetSysTime(&now);
    elapsed = (LONG)(now.tv_secs - k->play_start.tv_secs) * 1000
        + ((LONG)now.tv_micro - (LONG)k->play_start.tv_micro) / 1000 - k->latency_ms;
    if (elapsed >= 0)
    {
        index = (ULONG)elapsed / k->envelope_ms;
        if (index < k->envelope_base)
            index = k->envelope_base;
        index -= k->envelope_base;
        if (index >= k->envelope_length)
        {
            /* The reply has been heard: dark until the worker reports the end. */
            set(k->kitt, MUIA_Kitt_Level, 0);
            return;
        }
        level = k->envelope[index] * (ULONG)KITT_LEVEL_MAX / k->envelope_peak;
    }
    set(k->kitt, MUIA_Kitt_Level, level);
    k->frames++;
    /* Tests: capture the display while the reply is being spoken. */
    if (k->frames == 12 || k->frames == 30)
        snapshot(k, k->frames == 12 ? "speaking-1" : "speaking-2");
    arm_timer(k);
}

static void start_playback(struct Kitty *k)
{
    stop_playback(k);
    if (!k->envelope_length || !k->envelope_peak || !k->timer_open)
        return;
    GetSysTime(&k->play_start);
    k->playing = TRUE;
    k->frames = 0;
    arm_timer(k);
}

static const char *stage_name(ULONG stage)
{
    switch (stage)
    {
    case VOICE_CAPTURING: return "Listening";
    case VOICE_TRANSCRIBING: return "Transcribing";
    case VOICE_GENERATING: return "Thinking";
    case VOICE_PHONEMIZING:
    case VOICE_SYNTHESIZING: return "Preparing speech";
    case VOICE_PLAYING: return "Speaking";
    case VOICE_WAITING: return "Waiting for the wake word";
    }
    return "Ready";
}

static void trace(struct Kitty *k, const char *format, const char *value)
{
    printf(format, value);
    printf("\n");
    fflush(stdout);
    (void)k;
}

static void snapshot(struct Kitty *k, const char *name)
{
    ULONG signals = 0;
    int i;

    if (!k->snapshots)
        return;
    for (i = 0; i < 5; i++)
        DoMethod(k->app, MUIM_Application_NewInput, (IPTR)&signals);
    printf("snapshot %s\n", name);
    fflush(stdout);
    Delay(60);
}

/* The transcript keeps the newest text; the oldest whole lines go first. */
static void append(struct Kitty *k, const char *who, const char *line)
{
    size_t used = strlen(k->text), need = strlen(who) + strlen(line) + 4;

    while (used + need >= sizeof k->text && used > 0)
    {
        char *next = strchr(k->text, '\n');
        size_t drop = next ? (size_t)(next - k->text) + 1 : used;

        memmove(k->text, k->text + drop, used - drop + 1);
        used -= drop;
    }
    if (need >= sizeof k->text)
        return;
    snprintf(k->text + used, sizeof k->text - used, "\33b%s\33n %s\n", who, line);
    set(k->transcript, MUIA_Floattext_Text, (IPTR)k->text);
    set(k->transcript, MUIA_List_Active, MUIV_List_Active_Bottom);
}

static void controls(struct Kitty *k)
{
    BOOL idle = k->ready && !k->busy && !k->quitting;

    set(k->send, MUIA_Disabled, !idle);
    set(k->talk, MUIA_Disabled, !idle);
    set(k->input, MUIA_Disabled, !idle);
    set(k->stop, MUIA_Disabled, !k->busy || k->quitting);
    set(k->reset, MUIA_Disabled, !idle);
    set(k->hands, MUIA_Disabled, !k->spoken || !k->ready || k->quitting);
}

/* Hands-free on or off; the worker starts or ends it when idle. */
static void hands_free(struct Kitty *k, BOOL on)
{
    if (on == k->handsfree || !k->ready || k->quitting)
        return;
    if (!voice_client_send(&k->client, VOICE_HANDSFREE, on ? "on" : "off", NULL, NULL))
        on = FALSE;
    k->handsfree = on;
    nnset(k->hands, MUIA_Selected, on);
    trace(k, "handsfree=%s", on ? "on" : "off");
    if (!on && !k->busy)
        show_state(k, "Ready");
}

static void show_state(struct Kitty *k, const char *state)
{
    set(k->state, MUIA_Text_Contents, (IPTR)state);
    trace(k, "state=%s", state);
}

static BOOL send_turn(struct Kitty *k, ULONG type, const char *text)
{
    if (!k->ready || k->busy || k->quitting)
        return FALSE;
    char utf8[VOICE_LINE], shown[VOICE_LINE];

    if (text)
    {
        to_utf8(text, utf8, sizeof utf8);
        to_display(utf8, shown, sizeof shown);
        text = utf8;
    }
    if (!voice_client_send(&k->client, type, text, type == VOICE_LISTEN_TURN ? k->replay : NULL, NULL))
    {
        show_state(k, "Worker refused the command");
        return FALSE;
    }
    k->busy = TRUE;
    if (type == VOICE_TEXT_TURN)
        append(k, "You:", shown);
    controls(k);
    return TRUE;
}

static void quit(struct Kitty *k)
{
    if (k->quitting)
        return;
    k->quitting = TRUE;
    stop_playback(k);
    show_state(k, "Closing");
    if (k->worker_gone || !voice_client_send(&k->client, VOICE_QUIT, NULL, NULL, NULL))
        k->worker_gone = TRUE;
    controls(k);
}


/* Start the next scripted turn; after the last one, quit if asked. */
static void next_step(struct Kitty *k)
{
    if (k->script && *k->script)
        send_turn(k, VOICE_TEXT_TURN, (const char *)*k->script++);
    else if (k->script_listen)
    {
        k->script_listen = FALSE;
        send_turn(k, VOICE_LISTEN_TURN, NULL);
    }
    else if (k->script_quit)
        quit(k);
}

static void handle(struct Kitty *k, struct VoiceEvent *event, BOOL quit_after_turn)
{
    char status[64];

    /* Events of an ended session describe work that no longer exists. */
    if (event->type != VOICE_READY && event->type != VOICE_EXIT && event->type != VOICE_STOPPED
        && event->type != VOICE_RESET_DONE && event->generation != k->generation)
        return;
    switch (event->type)
    {
    case VOICE_READY:
        k->ready = event->status == 0;
        k->generation = event->generation;
        if (k->ready)
            show_state(k, "Ready");
        else
        {
            snprintf(status, sizeof status, "Model not loaded (status %ld)", (long)event->status);
            show_state(k, status);
        }
        controls(k);
        snapshot(k, "ready");
        break;
    case VOICE_STATE:
        /* In hands-free mode the worker starts turns itself. */
        if (event->stage != VOICE_WAITING && !k->busy)
        {
            k->busy = TRUE;
            controls(k);
        }
        show_state(k, stage_name(event->stage));
        if (event->stage == VOICE_PLAYING)
            start_playback(k);
        else
            stop_playback(k);
        snapshot(k, stage_name(event->stage));
        break;
    case VOICE_WAKE:
        snprintf(status, sizeof status, "%ld", (long)event->status);
        trace(k, "wake=%s", status);
        if (event->status == 2)
        {
            /* Armed: the phrase belongs to the model, not to KITTY. */
            char phrase[VOICE_LINE], shown[VOICE_LINE + 32];

            to_display(event->text, phrase, sizeof phrase);
            if (*phrase)
                snprintf(shown, sizeof shown, "Say \"%s\"", phrase);
            else
                snprintf(shown, sizeof shown, "Waiting for the wake word");
            show_state(k, shown);
        }
        else if (event->status == 1)
            show_state(k, "Wake word heard");
        else if (event->status < 0)
        {
            k->handsfree = FALSE;
            nnset(k->hands, MUIA_Selected, FALSE);
            show_state(k, "Hands-free is not available (see KITTY.log)");
        }
        break;
    case VOICE_HEARD:
    {
        char shown[VOICE_TEXT];

        to_display(event->text, shown, sizeof shown);
        append(k, "You:", shown);
        trace(k, "heard=%s", event->text);
        break;
    }
    case VOICE_ENVELOPE_MORE:
        if (event->status > 0 && event->status <= VOICE_TEXT && k->envelope_length)
        {
            ULONG count = (ULONG)event->status, i;

            if (k->envelope_length + count > sizeof k->envelope)
            {
                /* Drop what has been heard: the windows before the frame now. */
                struct timeval now;
                ULONG heard;

                GetSysTime(&now);
                heard = ((now.tv_secs - k->play_start.tv_secs) * 1000
                         + ((LONG)now.tv_micro - (LONG)k->play_start.tv_micro) / 1000) / k->envelope_ms;
                heard = heard > k->envelope_base ? heard - k->envelope_base : 0;
                if (heard > k->envelope_length)
                    heard = k->envelope_length;
                memmove(k->envelope, k->envelope + heard, k->envelope_length - heard);
                k->envelope_length -= heard;
                k->envelope_base += heard;
            }
            if (k->envelope_length + count > sizeof k->envelope)
                count = sizeof k->envelope - k->envelope_length;
            memcpy(k->envelope + k->envelope_length, event->text, count);
            for (i = 0; i < count; i++)
                if (k->envelope[k->envelope_length + i] > k->envelope_peak)
                    k->envelope_peak = k->envelope[k->envelope_length + i];
            k->envelope_length += count;
            k->envelope_pieces++;
        }
        break;
    case VOICE_ENVELOPE:
    {
        ULONG i;

        k->envelope_length = event->status > 0 && event->status <= VOICE_TEXT ? (ULONG)event->status : 0;
        k->envelope_base = 0;
        k->envelope_pieces = 1;
        k->envelope_ms = event->stage ? event->stage : 20;
        k->envelope_peak = 0;
        memcpy(k->envelope, event->text, k->envelope_length);
        for (i = 0; i < k->envelope_length; i++)
            if (k->envelope[i] > k->envelope_peak)
                k->envelope_peak = k->envelope[i];
        snprintf(status, sizeof status, "%lu windows of %lu ms, peak %lu", (unsigned long)k->envelope_length,
                 (unsigned long)k->envelope_ms, (unsigned long)k->envelope_peak);
        trace(k, "envelope=%s", status);
        break;
    }
    case VOICE_REPLY:
    {
        char shown[VOICE_TEXT];

        to_display(event->text, shown, sizeof shown);
        append(k, "KITTY:", shown);
        trace(k, "reply=%s", event->text);
        trace(k, "shown=%s", shown);
        break;
    }
    case VOICE_TURN_DONE:
        stop_playback(k);
        snprintf(status, sizeof status, "%lu windows in %lu pieces",
                 (unsigned long)(k->envelope_base + k->envelope_length), (unsigned long)k->envelope_pieces);
        trace(k, "envelope_total=%s", status);
        k->envelope_length = 0;
        k->envelope_pieces = 0;
        k->busy = FALSE;
        k->turns++;
        switch (event->status)
        {
        case VOICE_TURN_REPLIED: show_state(k, "Ready"); break;
        case VOICE_TURN_NO_UTTERANCE: show_state(k, "Nothing heard"); break;
        case VOICE_TURN_STT_REJECTED: show_state(k, "Not understood"); break;
        case VOICE_TURN_IGNORED: show_state(k, "Ignored"); break;
        case VOICE_TURN_STOPPED: show_state(k, "Stopped"); break;
        /* Full duplex: the person spoke over the reply (the worker normally
           continues with what they said before this event arrives). */
        case VOICE_TURN_INTERRUPTED: show_state(k, "Interrupted"); break;
        default:
            show_state(k, "Turn failed");
            append(k, "KITTY:", k->error_log[0] ? "(this turn failed; details in KITTY.log)" : "(this turn failed)");
            break;
        }
        snprintf(status, sizeof status, "%ld", (long)event->status);
        trace(k, "turn_done=%s", status);
        controls(k);
        snapshot(k, "turn-done");
        if (quit_after_turn)
            next_step(k);
        break;
    case VOICE_STOPPED:
    case VOICE_RESET_DONE:
        k->generation = event->generation;
        stop_playback(k);
        k->envelope_length = 0;
        if (event->type == VOICE_RESET_DONE)
        {
            k->text[0] = 0;
            set(k->transcript, MUIA_Floattext_Text, (IPTR)"");
            show_state(k, "Conversation cleared");
        }
        else
            show_state(k, "Stopped");
        k->busy = FALSE;
        controls(k);
        break;
    case VOICE_EXIT:
        k->exit_seen = TRUE;
        k->exit_status = event->status;
        k->exit_expunged = (LONG)event->stage;
        break;
    }
}

static Object *build(struct Kitty *k, struct MUI_CustomClass *mcc)
{
    k->kitt = NewObject(mcc->mcc_Class, NULL, MUIA_Weight, 60, TAG_DONE);
    return ApplicationObject,
        MUIA_Application_Title, (IPTR)"KITTY",
        MUIA_Application_Base, (IPTR)"KITTY",
        MUIA_Application_Description, (IPTR)"Voice assistant",
        SubWindow, (IPTR)(k->window = WindowObject,
            MUIA_Window_Title, (IPTR)"KITTY",
            MUIA_Window_ID, MAKE_ID('K','T','T','Y'),
            MUIA_Window_Width, 620,
            MUIA_Window_Height, 360,
            WindowContents, (IPTR)VGroup,
                Child, (IPTR)HGroup,
                    Child, (IPTR)k->kitt,
                    Child, (IPTR)VGroup,
                        MUIA_Weight, 240,
                        Child, (IPTR)(k->state = TextObject, TextFrame, MUIA_Background, MUII_TextBack,
                            MUIA_Text_Contents, (IPTR)"Starting", End),
                        Child, (IPTR)ListviewObject,
                            MUIA_Listview_Input, FALSE,
                            MUIA_Listview_List, (IPTR)(k->transcript = FloattextObject, ReadListFrame, End),
                        End,
                    End,
                End,
                Child, (IPTR)HGroup,
                    Child, (IPTR)(k->input = StringObject, StringFrame, MUIA_String_MaxLen, VOICE_LINE - 1,
                        MUIA_CycleChain, 1, End),
                    Child, (IPTR)(k->send = SimpleButton("_Send")),
                    Child, (IPTR)(k->talk = SimpleButton("_Talk")),
                    Child, (IPTR)(k->stop = SimpleButton("S_top")),
                    Child, (IPTR)(k->reset = SimpleButton("_Reset")),
                    Child, (IPTR)(k->hands = TextObject, ButtonFrame, MUIA_Background, MUII_ButtonBack,
                        MUIA_InputMode, MUIV_InputMode_Toggle, MUIA_Text_PreParse, (IPTR)"\33c",
                        MUIA_Text_Contents, (IPTR)"_Hands-free", MUIA_Text_HiChar, 'h',
                        MUIA_ControlChar, 'h', MUIA_CycleChain, 1, End),
                End,
            End,
        End),
    End;
}

int main(void)
{
    static struct Kitty k;
    struct MUI_CustomClass *mcc;
    IPTR options[9] = { 0 };
    struct RDArgs *rdargs;
    const char *model;
    STRPTR *say;
    BOOL listen, quit_after, hands_at_start;
    ULONG signals = 0;
    int rc = 20, exited = 0, scripted;

    rdargs = ReadArgs("MODEL/A,SPEAK/S,SAY/K/M,LISTEN/S,REPLAY/K,QUIT/S,SNAPSHOTS/S,LATENCY/K/N,HANDSFREE/S",
                      options, NULL);
    if (!rdargs)
    {
        PrintFault(IoErr(), "KITTY");
        return 20;
    }
    model = (const char *)options[0];
    say = (STRPTR *)options[2];
    listen = options[3] != 0;
    k.replay = (const char *)options[4];
    quit_after = options[5] != 0;
    k.snapshots = options[6] != 0;
    k.latency_ms = options[7] ? *(LONG *)options[7] : 0;
    k.spoken = options[1] != 0;
    hands_at_start = options[8] != 0 && k.spoken;
    if ((k.timer_port = CreateMsgPort())
        && (k.timer = (struct timerequest *)CreateIORequest(k.timer_port, sizeof *k.timer))
        && !OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ, &k.timer->tr_node, 0))
    {
        k.timer_open = TRUE;
        TimerBase = k.timer->tr_node.io_Device;
    }
    scripted = (say && *say) || listen;
    k.script = say;
    k.script_listen = listen;
    k.script_quit = quit_after;

    if ((CodesetsBase = OpenLibrary(CODESETSNAME, CODESETSVER)))
        system_codeset = CodesetsFindA(NULL, NULL);
    if (!(mcc = Kitt_CreateClass()))
        goto out;
    if (!(k.app = build(&k, mcc)))
    {
        printf("kitty=fail (window)\n");
        goto out;
    }
    DoMethod(k.window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)k.app, 2,
             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(k.input, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, (IPTR)k.app, 2,
             MUIM_Application_ReturnID, ID_SEND);
    DoMethod(k.send, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)k.app, 2, MUIM_Application_ReturnID, ID_SEND);
    DoMethod(k.talk, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)k.app, 2, MUIM_Application_ReturnID, ID_TALK);
    DoMethod(k.stop, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)k.app, 2, MUIM_Application_ReturnID, ID_STOP);
    DoMethod(k.reset, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)k.app, 2, MUIM_Application_ReturnID, ID_RESET);
    DoMethod(k.hands, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, (IPTR)k.app, 2, MUIM_Application_ReturnID, ID_HANDS);
    controls(&k);
    set(k.window, MUIA_Window_Open, TRUE);
    set(k.window, MUIA_Window_ActiveObject, (IPTR)k.input);

    /* The worker and its helpers report errors on the error stream they
       inherit. From a Shell that is its console: written to, it would open
       a console window over KITTY. Send them to a log file instead and show
       failures in the window. */
    BPTR error_log = BNULL, old_error = BNULL;
    static const char *const logs[] = {"T:KITTY.log", "RAM:KITTY.log"};
    /* No "insert volume" requester when T: is not assigned. */
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR window = self->pr_WindowPtr;
    self->pr_WindowPtr = (APTR)-1;
    for (unsigned i = 0; i < 2 && !error_log; i++)
        if ((error_log = Open((CONST_STRPTR)logs[i], MODE_NEWFILE)))
            snprintf(k.error_log, sizeof k.error_log, "%s", logs[i]);
    self->pr_WindowPtr = window;
    if (error_log)
    {
        old_error = SelectErrorOutput(error_log);
        trace(&k, "error_log=%s", k.error_log);
    }
    int started = voice_client_start(&k.client, model, options[1] ? "--speak" : "--chatml");
    if (error_log)
        SelectErrorOutput(old_error);
    if (!started)
    {
        show_state(&k, "Voice worker did not start");
        k.worker_gone = TRUE;
    }

    for (;;)
    {
        LONG id = DoMethod(k.app, MUIM_Application_NewInput, (IPTR)&signals);
        struct VoiceEvent *event;
        ULONG received = 0, timer_signal;

        if (id == (LONG)MUIV_Application_ReturnID_Quit)
            quit(&k);
        else if (id == ID_SEND)
        {
            IPTR text = 0;

            get(k.input, MUIA_String_Contents, &text);
            if (text && *(char *)text && send_turn(&k, VOICE_TEXT_TURN, (const char *)text))
                set(k.input, MUIA_String_Contents, (IPTR)"");
        }
        else if (id == ID_TALK)
            send_turn(&k, VOICE_LISTEN_TURN, NULL);
        else if (id == ID_STOP && k.busy)
            voice_client_send(&k.client, VOICE_STOP, NULL, NULL, NULL);
        else if (id == ID_RESET && k.ready && !k.busy)
            voice_client_send(&k.client, VOICE_RESET, NULL, NULL, NULL);
        else if (id == ID_HANDS)
        {
            IPTR selected = 0;

            get(k.hands, MUIA_Selected, &selected);
            hands_free(&k, selected != 0);
        }

        if (k.worker_gone)
        {
            if (k.quitting)
                break;
            if (signals)
            {
                signals = Wait(signals | SIGBREAKF_CTRL_C);
                if (signals & SIGBREAKF_CTRL_C)
                    quit(&k);
            }
            continue;
        }
        if (!signals)
            continue;
        /* Wait for GUI input and worker events together. */
        timer_signal = k.timer_port ? 1UL << k.timer_port->mp_SigBit : 0;
        event = voice_client_next(&k.client, signals | SIGBREAKF_CTRL_C | timer_signal, &received, &exited);
        if ((received & timer_signal) && k.timer_pending && CheckIO(&k.timer->tr_node))
            playback_frame(&k);
        if (event)
        {
            BOOL first_ready = event->type == VOICE_READY && !k.ready;

            handle(&k, event, quit_after && scripted);
            voice_client_done(&k.client, event);
            if (first_ready && k.ready && hands_at_start)
                hands_free(&k, TRUE);
            if (first_ready && k.ready && scripted)
                next_step(&k);
            else if (first_ready && !k.ready && quit_after)
                quit(&k);
        }
        else if (exited)
        {
            k.worker_gone = TRUE;
            if (!k.quitting)
                show_state(&k, "Voice worker ended");
            controls(&k);
        }
        if (received & SIGBREAKF_CTRL_C)
        {
            if (k.busy)
                voice_client_send(&k.client, VOICE_STOP, NULL, NULL, NULL);
            quit(&k);
        }
    }
    if (k.client.worker)
    {
        int complete = voice_client_finish(&k.client);

        printf("worker_exit=%ld expunged=%ld commands_back=%d\n", (long)k.exit_status,
               (long)k.exit_expunged, complete);
        rc = k.exit_seen && k.exit_status == 0 && complete ? 0 : 10;
    }
    if (error_log)
        Close(error_log);
    stop_playback(&k);
    set(k.window, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(k.app);
    printf(rc == 0 ? "kitty=pass (%d turns)\n" : "kitty=fail (%d turns)\n", k.turns);
out:
    if (k.timer_open)
        CloseDevice(&k.timer->tr_node);
    if (k.timer)
        DeleteIORequest((struct IORequest *)k.timer);
    if (k.timer_port)
        DeleteMsgPort(k.timer_port);
    Kitt_DeleteClass(mcc);
    if (CodesetsBase)
        CloseLibrary(CodesetsBase);
    FreeArgs(rdargs);
    return rc;
}
