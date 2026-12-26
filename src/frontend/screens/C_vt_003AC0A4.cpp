// Front-end screen C_vt_003AC0A4 (g_screenMgr+0xD90) (config/tu_split.csv tu 185, 0x72CC0-0x73AE0,
// .CRT$XCU segment 178: headers H1 H2 H3 H5 H4 H6). Not yet decompiled: 0x72CC0, 0x73060, 0x732E0,
// 0x73490 and the rest. A results screen that queues rows (kind/argument/value triples) and plays
// them out through the tally widget g_widgetMgr+0x6468.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "fx/fxtypes.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "vehicle/netsnapshot.h"
#include "frontend/fescreen.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_onlinePlayers
#include "app/racetask.h"
#include "race/playerflow.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB4C0.h"
#include "game/eventrequest.h"
#include "core/textbank.h"

// The file's own constants, in the game's order (row 193 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krRowRevealSeconds = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants193(float r) { return r * krPopupWidth; }

// ---- screens_005.cpp until q2x (tools/filemerge.py) ----
// Slot 38 of the session's mode object (g_session + 0x1B8) read as a bool; the 38 dummies place it.
struct CModeBoolView38
{
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual bool Slot38();
};

// Restarts the full-screen fader in `style` on its two heap layers (same block as C_vt_003AC06C.cpp). The
// original's helper held a 16-byte object the optimiser deleted: kept in a helper that calls nothing, the dead
// CVec4 realigns the caller (`and esp,-16`) without moving the callees' parameters (match_m22 / M32).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    int layer = g_widgetMgr.m_w0000.m_layer;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_64 = g_feFade.m_19fd;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    return layer;
}

// FUNCTION: 0x00072a30 Func_72A30 (matches with the ddc src/driver (esc239: the driver passes &g_screenMgr.m_s0D90 as the game's caller does, and escapes g_feFlag_55927D); earlier notes: esc188 276 -> 161: the Func_CA3A0 stand-in gave this=ECX (game EBX); two locals live across its clobbers now take ESI/EDI and `this` arrives in EBX, which brings back the game's split EBX zero web. Left: register homes after the session test (game `cmp al,bl`, a zero in EBX across the vcall). Earlier note, one attempt only: logic follows the disassembly, but the frame/register homes differ (game and esp,-16 with push ecx, ours and esp,-16 with EBX/EBP pushes and the session test first) and the 16-aligned callee stand-ins/Slot38 vcall are untuned; tried: single compile)
// Makes the results screen (g_screenMgr.m_s0D90) current (phase 2), opens the fader and the prompt
// widgets, shows the two-line caption for the local result and clears the row queue
// (layout: C_vt_003AC0A4.cpp CRowQueue).
// Enters the two-player-aware frontend screen: resets fade/state, starts the fader, sets the title text and clears the per-player rows.
bool __stdcall Func_72A30(void *screen)
{
    char *screenBytes = (char *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    screenBytes[0x178] = g_session && (void *)g_session == (void *)&g_game.crashSetup2P;

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int layer = FeFaderBegin(&fader, 8);
    (void)layer;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    int textOffset;
    CModeBoolView38 *mode;
    bool hasMode = false;
    if (g_session && (mode = *(CModeBoolView38 **)((char *)g_session + 0x1B8)) != 0)
        hasMode = mode->Slot38();
    if (hasMode)
        textOffset = *(unsigned char *)((char *)&g_game + 0x2E181);
    else
        textOffset = 0;
    if (screenBytes[0x178]) {
        textOffset *= 2;
        g_widgetMgr.m_w0D08.Func_CA3A0(g_textBank->strings[0x2F4 + textOffset], g_textBank->strings[0x2F5 + textOffset]);
    } else
        g_widgetMgr.m_w0D08.Func_CA3A0(g_textBank->strings[0x2F4 + textOffset], 0);

    *(float *)(screenBytes + 0x170) = -1.0f;
    screenBytes[0x176] = 0;
    screenBytes[0x177] = 0;
    screenBytes[0x179] = 0;
    int *row = (int *)(screenBytes + 0x78);
    int *pos = (int *)(screenBytes + 0x168);
    for (int player = 2; player != 0; player--) {
        pos[-2] = 0;
        pos[0] = 0;
        int *cells = row;
        for (int j = 0; j < 29; j++)
            cells[j] = 0;
        pos++;
        row += 29;
    }
    int *kind = (int *)(screenBytes + 4);
    for (int j = 0; j < 29; j++)
        kind[j] = 0x15;
    screenBytes[0x175] = 0;
    screenBytes[0x174] = 0;
    return true;
}
// ---- end of it ----

#define g_73E118 IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118

// Where the private m_data of C_vt_003AC0A4 keeps its fields.
// MERGE ITEM: replace C_vt_003AC0A4::m_data[0x178] with these members.
// The queue length and the playout index sit at +0x174/+0x175, and the split-screen flag at +0x178.
struct CRowQueue
{
    char pad000[0x160];
    int  pos[2];                        // +0x160
    int  limit[2];                      // +0x168 (the pair is indexed 0/1 with pos)
    char pad170[4];
    unsigned char count;                // +0x174 rows queued
    unsigned char next;                 // +0x175 next row to start
    unsigned char phase;                // +0x176 0 = waiting, 1 = playing the rows out, 2 = done
    bool started;                       // +0x177
    bool splitScreen;                   // +0x178
};

static inline int *Kind(void *s)  { return (int *)((char *)s + 0x04); }
static inline int *Arg(void *s)   { return (int *)((char *)s + 0x78); }
static inline int *Value(void *s) { return (int *)((char *)s + 0xEC); }
static inline CRowQueue *Q(void *s) { return (CRowQueue *)s; }
typedef int RowColumn[29];              // Kind, Arg and Value are columns [0..2] of one table at +0x04
static inline RowColumn *Columns(void *s) { return (RowColumn *)((char *)s + 0x04); }

// TallyStartRow 0xB5D80 (widgets_002) is declared in frontend/C_vt_003AB488.h.

bool FlowsPaused();                     // 0x167DC0
struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };
#define g_73B934 IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 racer 0's takedown flags (g_raceState.racerPool[0] + 0x1764); racer 1's at +0x27E0

// FUNCTION: 0x00072cc0 ?Slot0@C_vt_003AC0A4@@UAEXXZ
// Per-frame update of the results screen: a pad press skips ahead to the last rows; while waiting it
// starts the row play-out, then steps the tally rows until they are done.
void C_vt_003AC0A4::Slot0()
{
    CRowQueue *rows = Q(this);
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (rows->phase == 1 && *(short *)((char *)player + 0x40) != 0 && rows->next < rows->count - 2) {
        rows->next = rows->count - 2;
        g_widgetMgr.m_w6468.ResetTally();
        g_widgetMgr.m_w6468.FreeRows();
        int firstRow = g_73B938;
        rows->pos[0] = 0;
        g_widgetMgr.m_w0D08.Func_CA700(firstRow, false);
        if (rows->splitScreen) {
            int secondRow = *(int *)((char *)&g_raceState.racerPool[1] + 0x1768);
            rows->pos[1] = 0;
            g_widgetMgr.m_w0D08.Func_CA700(secondRow, true);
        }
    }
    switch (rows->phase) {
    case 0: {
        if (*(short *)((char *)player + 0x40) != 0)
            rows->started = true;
        if (!rows->started && !FlowsPaused()) {
            Slot2();
            return;
        }
        SModeTimer *timer = (SModeTimer *)&g_effectsManager;
        if (timer->state == 0) {
            timer->value = 0.0f;
            timer->state = 1;
            timer->limit = 0.5f;
            return;
        }
        if (timer->state == 1 && !(timer->value > timer->limit * 0.5f))
            return;
        if (g_fe_5A3759) {
            rows->phase = 2;
            return;
        }
        rows->phase = 1;
        rows->started = false;
        int firstRacer, secondRacer;
        if (*((char *)&g_breakerState + 0x4fb)) {
            firstRacer = 1;
            secondRacer = 0;
        } else {
            firstRacer = 0;
            secondRacer = 1;
        }
        int firstRow = *(int *)((char *)&g_raceState.racerPool[firstRacer] + 0x1754);
        rows->pos[0] = 0;
        g_widgetMgr.m_w0D08.Func_CA700(firstRow, false);
        if (rows->splitScreen) {
            int secondRow = *(int *)((char *)&g_raceState.racerPool[secondRacer] + 0x1754);
            rows->pos[1] = 0;
            g_widgetMgr.m_w0D08.Func_CA700(secondRow, true);
        }
        g_widgetMgr.m_w6468.Open();
        Func_73060();
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x19, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x19, 0);
        break;
    }
    case 1:
        if (Func_72FE0())
            rows->phase = 2;
        break;
    case 2:
        if (!rows->started) {
            g_feFade.m_result = 0x40;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            g_widgetMgr.m_w6468.ResetTally();
            rows->started = true;
        }
        break;
    }
}

// FUNCTION: 0x00072f50
void C_vt_003AC0A4::Slot2()
{
    CRowQueue *q = Q(this);
    float rate = g_timeStep;
    int rows = (q->splitScreen != 0) + 1;
    for (int i = 0; i < rows; i++) {
        int cur = q->pos[i];
        int limit = q->limit[i];
        int n = (int)((float)(limit - cur) / (krRowRevealSeconds / rate));
        if (n > 0) {
            q->pos[i] = cur + n;
            if (q->pos[i] > limit)
                q->pos[i] = limit;
            g_widgetMgr.m_w0D08.Func_CA700(q->pos[i], i == 1);
        }
    }
}

// FUNCTION: 0x00072fe0
bool C_vt_003AC0A4::Func_72FE0()
{
    CRowQueue *q = Q(this);
    if (q->count) {
        // b3x: +0xD8 is loaded first (0x72FEB), +0xD4 added: a last sum loads its operands in source order
        float t = *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD4) + *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD8);
        if (g_audioTime > t) {
            unsigned char i = q->next;
            if (i >= q->count) {
                g_widgetMgr.m_w6468.ResetTally();
                g_widgetMgr.m_w6468.Release();
                return true;
            }
            TallyStartRow(Kind(this)[i], &g_widgetMgr.m_w6468, Arg(this)[i], Value(this)[i]);
            q->next++;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x00073060
// Queues the result rows of the screen: the crash-breaker awards (when any were earned), the
// per-player takedown rows, then the mode's closing rows.
void C_vt_003AC0A4::Func_73060()
{
    CRowQueue *queue = Q(this);
    queue->count = 0;
    queue->next = 0;
    int numPlayers = (queue->splitScreen != 0) + 1;
    unsigned char totalAwards = 0;
    for (int i = 0; i < numPlayers; i++)
        totalAwards += g_breakerState.m_numAwards[g_raceState.racerPool[i].progress.slot];
    if (totalAwards > 0) {
        Kind(this)[queue->count] = 0;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Func_732E0();
        Kind(this)[queue->count] = 1;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Kind(this)[queue->count] = 6;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    bool anyTakedowns = false;
    bool anyFlag8 = false;
    CRacer *racer = g_raceState.racerPool;
    for (int i = 0; i < numPlayers; i++) {
        unsigned char flags = *((unsigned char *)racer + 0x1764);
        int numSet = 0;
        if (flags & 1)
            numSet++;
        if (flags & 4)
            numSet++;
        if (flags & 2)
            numSet++;
        if (numSet > 0)
            anyTakedowns = true;
        if (flags & 8)
            anyFlag8 = true;
        racer++;
    }
    if (anyTakedowns) {
        Kind(this)[queue->count] = 7;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Func_73490(anyFlag8);
        Kind(this)[queue->count] = 2;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    CLink *session = (CLink *)g_session;
    if (queue->splitScreen) {
        if (session->mode->V40()) {
            Func_739F0(anyFlag8);
        } else {
            Kind(this)[queue->count] = 0x14;
            Arg(this)[queue->count] = 0;
            Value(this)[queue->count] = 0;
            queue->count++;
        }
    } else {
        Kind(this)[queue->count] = 0x13;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        if ((void *)session->owner == (void *)&g_game.series)
            Func_73950();
    }
    Kind(this)[queue->count] = 2;
    Arg(this)[queue->count] = 0;
    Value(this)[queue->count] = 0;
    queue->count++;
}

// FUNCTION: 0x000732e0 ?Func_732E0@C_vt_003AC0A4@@QAEXXZ
// (matched in the ddc project; the earlier best was 2, the two spill reloads after the inner award loop swapped)
// Queues the crash-breaker award rows: one header row per award of the player with the most awards
// (kind 3), then as many rows (kind 4, or 5 in split screen), whose arguments are each player's
// award kinds (player 0 in the arg column, player 1 in the value column).
void C_vt_003AC0A4::Func_732E0()
{
    CRowQueue *queue = Q(this);
    int numPlayers = (queue->splitScreen != 0) + 1;
    unsigned char headerStart = queue->count;
    unsigned char maxAwards = 0;
    for (int player = 0; player < numPlayers; player++) {
        unsigned char awardCount = g_breakerState.m_numAwards[g_raceState.racerPool[player].progress.slot];
        if (awardCount > maxAwards) {
            maxAwards = awardCount;
        }
    }
    unsigned char detailStart = headerStart + maxAwards;
    for (int row = 0; row < maxAwards; row++) {
        Kind(this)[queue->count] = 3;
        queue->count++;
    }
    for (int row = 0; row < maxAwards; row++) {
        if (queue->splitScreen) {
            Kind(this)[queue->count] = 5;
        } else {
            Kind(this)[queue->count] = 4;
        }
        queue->count++;
    }
    for (int player = 0; player < numPlayers; player++) {
        CRacer *racer = &g_raceState.racerPool[player];
        int slot = racer->progress.slot;
        int column = player * 29;
        bool shownBonus = false;
        for (int award = 0; award < maxAwards; award++) {
            switch (g_breakerState.m_awards[slot][award]) {
            case 1 :
                if (!shownBonus && g_breakerState.m_numAwards[slot + 4]) {
                    Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = 4;
                    shownBonus = true;
                } else {
                    Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = 1;
                }
                break;
            case 2 :
                Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = 2;
                break;
            case 3 :
                Arg(this)[column + headerStart + award] = 3;
                Arg(this)[column + detailStart + award] = 3;
                break;
            default :
                Arg(this)[column + headerStart + award] = 0;
                Arg(this)[column + detailStart + award] = 0;
                break;
            }
        }
    }
}

static __forceinline unsigned char RacerFlags(int i)
{
    return *((unsigned char *)&g_raceState.racerPool[i] + 0x1764);
}

// The row a player's takedown flags select (4..6, or 9 for none); `m` = the breaker state flag.
static __forceinline int PickRow(unsigned char a, unsigned char c, bool m)
{
    if (a & 1)
        return 4;
    if (m) {
        if (c & 1)
            return 4;
        if ((a & 4) && (c & 4))
            return 6;
        if ((a & 2) && (c & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

static __forceinline int RowArg(int pick)
{
    switch (pick) {
    case 4: return 7;
    case 5: return 5;
    case 6: return 6;
    }
    return 0;
}

// One player's row entry `a` (a byte in the game: movzx at every use): kind / argument / value.
static __forceinline void SetRowArg(void *s, int i, unsigned char a, int start, int v)
{
    Arg(s)[a + start + i * 29] = v;
}

static __forceinline void SetRow(void *s, unsigned char a, int start, int kind, int arg)
{
    Kind(s)[a + start] = kind;
    Arg(s)[a + start] = arg;
}

static __forceinline void SetRowAll(void *s, unsigned char a, int start, int kind, int arg, int value)
{
    Kind(s)[a + start] = kind;
    Arg(s)[a + start] = arg;
    Value(s)[a + start] = value;
}

// FUNCTION: 0x00073490 ?Func_73490@C_vt_003AC0A4@@QAEX_N@Z
// (k3s 35 -> MATCH: `unsigned char a` and the SetRowArg(.., 7) call written in both arms of the split-screen test. VC merges the
// two calls after counting their uses, which keeps i in EDX; with one call after the test the byte counter alone is 239, the
// two calls with an int counter 25. History of the older drafts: i3s 142 -> 106: the entry number is a byte passed to
// inlined row setters with an unsigned char parameter (the game's movzx per use), the mode read before the split-screen
// test (~3,000 forms climbed). Left: with `a` itself unsigned the game's `movzx edi,al` appears but every home turns (239-252);
// one register row in the first arm, `inc al` one block early. h13d 148 -> 142: the flag byte read through a reference, the maximum as ?: (~790 forms climbed). h10d 168 -> 148: `most` set after the player count, `any` right
// before the second loop, the breaker flag read last, a walked flag pointer. h8d 312 -> 168: the player indices picked again in
// the split-screen arm (-> 245 alone), PickRow on bytes, the flag bytes in locals, rb in if / else, the first loop
// indexed. Left: the game keeps rowKind in EBP and spills players; `most = 0` is stored after players there. w50f 392 -> 312 (338 vs 344 insns; `bool any = false; int most = 0;` declared FIRST in the function (before the splitScreen if/else) gives the game's frame slots [esp+0xf] any / [esp+0x10] most / [esp+0x14] players: declared before loop 2 (353) or before the max loop (327-340) the slots and homes differ, and `bool any; ... any = false;` later is 353 again); `Kind[a + start] = q->splitScreen ? 0xA : 9` is an if/else of two stores (the ternary made setne/add), and idxA/idxB are one if/else assigning both (the ternaries made setne/sete): the second half now has the game's branch shapes; the pointer-walked first loop keeps start in BL as the game. Tried w50f: start declared first (404), most declared first (366), `m` read at each PickRow call (370), the first loop indexed (388, zero register ebx hoisted), `char any`. Still: the game keeps players in EAX (spilled to [esp+0x14], most [esp+0x10]), rowKind in EBP, any in [esp+0xf] and start in EBX through loop 2; ours has players EDX, rowKind EAX, start in BL plus a spill copy at [esp+0xf], `most = 0` through a zero register (the game stores the immediate) and any in DL. Earlier note: the game keeps rowKind in EBP and spills players/most/any, with start in EBX after the first loop; ours keeps players in EBX, spills rowKind and start, and emits cmovg for the max; the logic, branch shapes and constants agree; tried: players/rowKind as setne vs if/else, start declared first vs after the max loop, == 2 compare in PickRow)
// Queues the takedown rows (flags 1/2/4 of each player's racer, swapped when `flag`), then the rows
// that name the winning combinations (kinds 0xB, 3, 0xC, 0xD).
void C_vt_003AC0A4::Func_73490(bool flag)
{
    CRowQueue *q = Q(this);
    int players, rowKind;
    if (q->splitScreen) {
        players = 2;
        rowKind = 0xA;
    } else {
        players = 1;
        rowKind = 9;
    }
    unsigned char start = q->count;
    int most = 0;
    for (int p = 0; p < players; p++) {
        const unsigned char &f = (&g_73B934)[p * 0x27e0];
        int n = 0;
        if (f & 1)
            n++;
        if (f & 4)
            n++;
        if (f & 2)
            n++;
        most = n > most ? n : most;
    }
    for (int j = 0; j < most; j++)
        Kind(this)[j + start] = rowKind;
    unsigned char a;                    // the entry within the player's rows
    bool any = false;
    for (int i = 0; i < players; i++) {
        a = 0;
        unsigned char f;
        if (flag)
            f = (i == 0) ? (&g_73B934)[0x27e0] : g_73B934;
        else
            f = (&g_73B934)[i * 0x27e0];
        if (f & 2) {
            SetRowArg(this, i, a++, start, 5);
        }
        if (f & 4) {
            SetRowArg(this, i, a++, start, 6);
        }
        if (f & 1) {
            SetRow(this, a++, start, 2, 0);
            if (q->splitScreen) {
                Kind(this)[a + start] = 0xA;
                SetRowArg(this, i, a++, start, 7);
            } else {
                Kind(this)[a + start] = 9;
                SetRowArg(this, i, a++, start, 7);
            }
            SetRowAll(this, a, start, 8, 0, 0);
            any = true;
        }
    }
    q->count = q->count + most;
    if (any)
        q->count = q->count + 2;
    int idxA, idxB;
    if (flag) {
        idxA = 1;
        idxB = 0;
    } else {
        idxA = 0;
        idxB = 1;
    }
    unsigned char flagsA = (&g_73B934)[idxA * 0x27e0];
    unsigned char flagsB;
    if (q->splitScreen)
        flagsB = (&g_73B934)[idxB * 0x27e0];
    else
        flagsB = 0;
    bool m = g_breakerState.m_4fa;
    int ra =RowArg(PickRow(flagsA, flagsB, m));
    int rb;
    if (!q->splitScreen) {
        rb = 0;
    } else {
        // The game picks the two player indices again here.
        if (flag) {
            idxB = 0;
            idxA = 1;
        } else {
            idxB = 1;
            idxA = 0;
        }
        rb = RowArg(PickRow((&g_73B934)[idxB * 0x27e0], (&g_73B934)[idxA * 0x27e0], m));
    }
    CB3GameMode *mode = ((CLink *)g_session)->mode;     // read before the split-screen test, as the game (0x737A7)
    if (q->splitScreen && mode->V39()) {
        Kind(this)[q->count] = 0xB;
        if (ra == 0 && rb == 0) {
            unsigned char f0 = (&g_73B934)[0];
            Arg(this)[q->count] = (f0 & 1) ? 7 : (f0 & 4) ? 6 : (f0 & 2) ? 5 : 0;
            int value;
            if (!q->splitScreen) {
                value = 0;
            } else {
                unsigned char f1 = (&g_73B934)[0x27e0];
                value = (f1 & 1) ? 7 : (f1 & 4) ? 6 : (f1 & 2) ? 5 : 0;
            }
            Value(this)[q->count] = value;
        } else {
            Arg(this)[q->count] = ra;
            Value(this)[q->count] = rb;
        }
        q->count++;
        Kind(this)[q->count] = 0xC;
        Arg(this)[q->count] = ra;
        Value(this)[q->count] = rb;
        q->count++;
    }
    if (ra != 0 || rb != 0) {
        Kind(this)[q->count] = 3;
        Arg(this)[q->count] = ra;
        Value(this)[q->count] = rb;
        q->count++;
        Kind(this)[q->count] = 0xD;
        Arg(this)[q->count] = ra;
        Value(this)[q->count] = rb;
        q->count++;
    }
}

// FUNCTION: 0x00073950
void C_vt_003AC0A4::Func_73950()
{
    CRowQueue *q = Q(this);
    switch (*(int *)((char *)&g_raceState + 0x1794)) {
    case 0:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xB;
        break;
    case 1:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xC;
        break;
    case 2:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xD;
        break;
    case 4:
        return;
    }
    Value(this)[q->count] = 0;
    q->count++;
}

// FUNCTION: 0x000739f0
// esc294: the three-way choice is written as three arms that each store Arg and Value; cl
// tail-merges the stores into one block with the value in ECX (`mov ecx,8; jg; mov ecx,9` after
// the shared compare). One `v` variable assigned in the arms hoisted `mov 8` above the jne (19).
void C_vt_003AC0A4::Func_739F0(bool flag)
{
    CRowQueue *q = Q(this);
    if (flag) {
        Kind(this)[q->count] = 0xE;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Kind(this)[q->count] = 0xF;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Kind(this)[q->count] = 0x10;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
    }
    int mine = g_73B938;
    int other = g_73E118;
    Kind(this)[q->count] = 0x12;
    if (mine == other) {
        Arg(this)[q->count] = 0xA;
        Value(this)[q->count] = 0xA;
    } else if (mine > other) {
        Arg(this)[q->count] = 8;
        Value(this)[q->count] = 8;
    } else {
        Arg(this)[q->count] = 9;
        Value(this)[q->count] = 9;
    }
    q->count++;
}
