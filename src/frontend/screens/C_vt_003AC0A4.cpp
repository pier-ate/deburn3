// Front-end screen C_vt_003AC0A4 (g_screenMgr+0xD90) (config/tu_split.csv tu 185, 0x72CC0-0x73AE0,
// .CRT$XCU segment 178: headers H1 H2 H3 H5 H4 H6). Not yet decompiled: 0x72CC0, 0x73060, 0x732E0,
// 0x73490 and the rest. A results screen that queues rows (kind/argument/value triples) and plays
// them out through the tally widget g_widgetMgr+0x6468.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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

// 0xB5D80 (not decompiled): starts a tally row; type=EAX, arg=ECX, tally=EDX, extra on the stack (ret 4).
void __stdcall TallyStartRow(int type, int arg, C_vt_003AB488 *tally, int extra);

bool FlowsPaused();                     // 0x167DC0
struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };

// FUNCTION: 0x00072cc0 ?Slot0@C_vt_003AC0A4@@UAEXXZ
// Per-frame update of the results screen: a pad press skips ahead to the last rows; while waiting it
// starts the row play-out, then steps the tally rows until they are done.
void C_vt_003AC0A4::Slot0()
{
    CONV_ALIGN_NEED();
    CRowQueue *q = Q(this);
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (q->phase == 1 && *(short *)((char *)player + 0x40) != 0 && q->next < q->count - 2) {
        q->next = q->count - 2;
        g_widgetMgr.m_w6468.ResetTally();
        g_widgetMgr.m_w6468.FreeRows();
        int first = g_73B938;
        q->pos[0] = 0;
        g_widgetMgr.m_w0D08.Func_CA700(first, false);
        if (q->splitScreen) {
            int second = *(int *)((char *)&g_raceState.racerPool[1] + 0x1768);
            q->pos[1] = 0;
            g_widgetMgr.m_w0D08.Func_CA700(second, true);
        }
    }
    switch (q->phase) {
    case 0: {
        if (*(short *)((char *)player + 0x40) != 0)
            q->started = true;
        if (!q->started && !FlowsPaused()) {
            Slot2();
            return;
        }
        SModeTimer *t = (SModeTimer *)&g_effectsManager;
        if (t->state == 0) {
            t->value = 0.0f;
            t->state = 1;
            t->limit = 0.5f;
            return;
        }
        if (t->state == 1 && !(t->value > t->limit * 0.5f))
            return;
        if (g_fe_5A3759) {
            q->phase = 2;
            return;
        }
        q->phase = 1;
        q->started = false;
        int a, b;
        if (*((char *)&g_breakerState + 0x4fb)) {
            a = 1;
            b = 0;
        } else {
            a = 0;
            b = 1;
        }
        int first = *(int *)((char *)&g_raceState.racerPool[a] + 0x1754);
        q->pos[0] = 0;
        g_widgetMgr.m_w0D08.Func_CA700(first, false);
        if (q->splitScreen) {
            int second = *(int *)((char *)&g_raceState.racerPool[b] + 0x1754);
            q->pos[1] = 0;
            g_widgetMgr.m_w0D08.Func_CA700(second, true);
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
            q->phase = 2;
        break;
    case 2:
        if (!q->started) {
            g_fe_557A68 = 0x40;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            g_widgetMgr.m_w6468.ResetTally();
            q->started = true;
        }
        break;
    }
}

// FUNCTION: 0x00072f50
void C_vt_003AC0A4::Slot2()
{
    CRowQueue *q = Q(this);
    float rate = g_audio4AE1FC;
    int rows = (q->splitScreen != 0) + 1;
    for (int i = 0; i < rows; i++) {
        int cur = q->pos[i];
        int limit = q->limit[i];
        int n = (int)((float)(limit - cur) / (0.25f / rate));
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
        float t = *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD8) + *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD4);
        if (g_audioTime > t) {
            unsigned char i = q->next;
            if (i >= q->count) {
                g_widgetMgr.m_w6468.ResetTally();
                g_widgetMgr.m_w6468.Release();
                return true;
            }
            TallyStartRow(Kind(this)[i], Arg(this)[i], &g_widgetMgr.m_w6468, Value(this)[i]);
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
    CRowQueue *q = Q(this);
    q->count = 0;
    q->next = 0;
    int players = (q->splitScreen != 0) + 1;
    unsigned char total = 0;
    for (int i = 0; i < players; i++)
        total += g_breakerState.m_numAwards[g_raceState.racerPool[i].progress.slot];
    if (total > 0) {
        Kind(this)[q->count] = 0;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Func_732E0();
        Kind(this)[q->count] = 1;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Kind(this)[q->count] = 6;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
    }
    bool any = false;
    bool flagB = false;
    CRacer *racer = g_raceState.racerPool;
    for (int i = 0; i < players; i++) {
        unsigned char f = *((unsigned char *)racer + 0x1764);
        int n = 0;
        if (f & 1)
            n++;
        if (f & 4)
            n++;
        if (f & 2)
            n++;
        if (n > 0)
            any = true;
        if (f & 8)
            flagB = true;
        racer++;
    }
    if (any) {
        Kind(this)[q->count] = 7;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Func_73490(flagB);
        Kind(this)[q->count] = 2;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
    }
    CLink *session = (CLink *)g_session;
    if (q->splitScreen) {
        if (session->mode->V40()) {
            Func_739F0(flagB);
        } else {
            Kind(this)[q->count] = 0x14;
            Arg(this)[q->count] = 0;
            Value(this)[q->count] = 0;
            q->count++;
        }
    } else {
        Kind(this)[q->count] = 0x13;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        if ((void *)session->owner == (void *)&g_game.series)
            Func_73950();
    }
    Kind(this)[q->count] = 2;
    Arg(this)[q->count] = 0;
    Value(this)[q->count] = 0;
    q->count++;
}

// FUNCTION: 0x000732e0 ?Func_732E0@C_vt_003AC0A4@@QAEXXZ (NONMATCHING only the two spill reloads after the inner award loop come out swapped: game reloads column base EAX then most EDX; tried: column = i*29 before/after slot/shown, racer pointer walk with i*29 - worse 36, function-scope column IV += 29 - worse 12, int copy of most as inner bound, Columns(this)[i+1][first+k] 2-D table - same 2, unsigned k - worse 5, row pointer col = Columns[i+1] - build fail, second computed per k - worse 294, int first/second - worse 198, int most - worse 111, unsigned players/i - worse 30-33, ++k - same 2, unsigned char shown - same 2, k != most - worse 5, if/else award chain - worse 69, players ternary - same 2, max via ternary - same 2, count = count + 1 - same 2, second store before first - worse 4, shown == 0 test - same 2; suspect: the outer column-offset / most spill assignment, set by an earlier statement; best score 2)
// Queues the crash-breaker award rows: one header row per award of the player with the most awards
// (kind 3), then as many rows (kind 4, or 5 in split screen), whose arguments are each player's
// award kinds (player 0 in the arg column, player 1 in the value column).
void C_vt_003AC0A4::Func_732E0()
{
    CRowQueue *q = Q(this);
    int players = q->splitScreen ? 2 : 1;
    unsigned char first = q->count;
    unsigned char most = 0;
    for (int i = 0; i < players; i++) {
        unsigned char n = g_breakerState.m_numAwards[g_raceState.racerPool[i].progress.slot];
        if (n > most)
            most = n;
    }
    unsigned char second = first + most;
    for (int n = most; n > 0; n--) {
        Kind(this)[q->count] = 3;
        q->count++;
    }
    for (int n = most; n > 0; n--) {
        if (q->splitScreen)
            Kind(this)[q->count] = 5;
        else
            Kind(this)[q->count] = 4;
        q->count++;
    }
    for (int i = 0; i < players; i++) {
        int slot = g_raceState.racerPool[i].progress.slot;
        unsigned char shown = 0;
        for (int k = 0; k < most; ++k) {
            switch (g_breakerState.m_awards[slot][k]) {
            case 1:
                if (shown == 0 && g_breakerState.m_numAwards[slot + 4] != 0) {
                    Columns(this)[i + 1][first + k] = 4;
                    Columns(this)[i + 1][second + k] = 4;
                    shown = 1;
                } else {
                    Columns(this)[i + 1][first + k] = 1;
                    Columns(this)[i + 1][second + k] = 1;
                }
                break;
            case 2:
                Columns(this)[i + 1][first + k] = 2;
                Columns(this)[i + 1][second + k] = 2;
                break;
            case 3:
                Columns(this)[i + 1][first + k] = 3;
                Columns(this)[i + 1][second + k] = 3;
                break;
            default:
                Columns(this)[i + 1][first + k] = 0;
                Columns(this)[i + 1][second + k] = 0;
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
static __forceinline int PickRow(unsigned a, unsigned c, bool m)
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

// FUNCTION: 0x00073490 ?Func_73490@C_vt_003AC0A4@@QAEX_N@Z (NONMATCHING register allocation: the game keeps rowKind in EBP and spills players/most/any, with start in EBX after the first loop; ours keeps players in EBX, spills rowKind and start, and emits cmovg for the max; the logic, branch shapes and constants agree; tried: players/rowKind as setne vs if/else, start declared first vs after the max loop, == 2 compare in PickRow)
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
    int most = 0;
    for (int i = 0; i < players; i++) {
        unsigned char f = RacerFlags(i);
        int n = 0;
        if (f & 1)
            n++;
        if (f & 4)
            n++;
        if (f & 2)
            n++;
        if (n > most)
            most = n;
    }
    unsigned char start = q->count;
    for (int j = 0; j < most; j++)
        Kind(this)[start + j] = rowKind;
    bool any = false;
    for (int i = 0; i < players; i++) {
        unsigned char f = flag ? RacerFlags(i == 0 ? 1 : 0) : RacerFlags(i);
        unsigned char a = 0;
        if (f & 2) {
            Arg(this)[i * 29 + a + start] = 5;
            a = 1;
        }
        if (f & 4) {
            Arg(this)[i * 29 + a + start] = 6;
            a++;
        }
        if (f & 1) {
            int r = a + start;
            a++;
            Kind(this)[r] = 2;
            Arg(this)[r] = 0;
            Kind(this)[a + start] = q->splitScreen ? 0xA : 9;
            Arg(this)[i * 29 + a + start] = 7;
            a++;
            Kind(this)[a + start] = 8;
            Arg(this)[a + start] = 0;
            Value(this)[a + start] = 0;
            any = true;
        }
    }
    q->count += most;
    if (any)
        q->count += 2;
    int idxA = flag ? 1 : 0;
    int idxB = flag ? 0 : 1;
    bool m = g_breakerState.m_4fa;
    int ra = RowArg(PickRow(RacerFlags(idxA), q->splitScreen ? RacerFlags(idxB) : 0, m));
    int rb = 0;
    if (q->splitScreen)
        rb = RowArg(PickRow(RacerFlags(idxB), RacerFlags(idxA), m));
    CLink *session = (CLink *)g_session;
    if (q->splitScreen && session->mode->V39()) {
        Kind(this)[q->count] = 0xB;
        if (ra == 0 && rb == 0) {
            unsigned char f0 = RacerFlags(0);
            Arg(this)[q->count] = (f0 & 1) ? 7 : (f0 & 4) ? 6 : (f0 & 2) ? 5 : 0;
            if (!q->splitScreen) {
                Value(this)[q->count] = 0;
            } else {
                unsigned char f1 = RacerFlags(1);
                Value(this)[q->count] = (f1 & 1) ? 7 : (f1 & 4) ? 6 : (f1 & 2) ? 5 : 0;
            }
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

// FUNCTION: 0x000739f0 (NONMATCHING the 8/9/0xA choice keeps V in ESI with mov 8 hoisted above jne, game sinks mov ecx,8 into the else arm; tried: if/else chains, nested ternary, default-first, !(a>b), a<b, a<=b, other>=mine, v=8 inside the else arm - compare not CSEd, inverted != arm - CSEd but 8/9 laid out first, store 0x12 after the choice - V in ECX but 8 still hoisted, globals read inline; suspect: an inline helper or goto shape for the three-way; best score 19)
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
    int other = *(int *)((char *)&g_raceState + 0x3F94);
    Kind(this)[q->count] = 0x12;
    int v = 8;
    if (mine == other)
        v = 0xA;
    else if (!(mine > other))
        v = 9;
    Arg(this)[q->count] = v;
    Value(this)[q->count] = v;
    q->count++;
}