// The results screen that counts up what an event earned (g_screenMgr+0xD90), for one player or two on one console:
// it queues rows (kind / argument / value triples) and plays them out through the tally widget g_widgetMgr+0x6468.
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
#include "frontend/online/lobbypage.h"                  // g_onlinePlayers
#include "app/racetask.h"
#include "track/racetasks.h"            // g_turnBasedChallenge
#include "race/playerflow.h"
#include "frontend/fecommon.h"
#include "frontend/helpbar.h"
#include "game/eventrequest.h"
#include "core/textbank.h"

// The file's own constants, in the game's order.
const float krRowRevealSeconds = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants193(float r) { return r * krPopupWidth; }

// Slot 38 of the session's mode object (g_session + 0x1B8) read as a bool; the 38 dummies place it.
struct CModeBoolView38
{
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset(); virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType();
    virtual bool IsTurnBased();
};

// Restarts the full-screen fader in `style` on its two layers. The layers must be read from g_widgetMgr.m_background, not
// through `w`.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_loadingShown = g_feFade.m_loading;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    return layer;
}

// CB3CrashAftermathPage's fields: the queue of the rows that the screen shows one after the other. A row has a kind and one
// or two figures.
struct CRowQueue
{
    void *vptr;
    int  kind[29];                      // +0x004 0x15 = none
    int  arg[29];                       // +0x078
    int  value[29];                     // +0x0EC
    int  pos[2];                        // +0x160
    int  limit[2];                      // +0x168 (the pair is indexed 0/1 with pos)
    float m_170;                        // +0x170 -1 at the start
    unsigned char count;                // +0x174 rows queued
    unsigned char next;                 // +0x175 next row to start
    unsigned char phase;                // +0x176 0 = waiting, 1 = playing the rows out, 2 = done
    bool started;                       // +0x177
    char splitScreen;                   // +0x178 (not a bool: 0x72A30 sets it with byte moves)
    char m_179;                         // +0x179
};
static inline CRowQueue *Q(void *s) { return (CRowQueue *)s; }

// FUNCTION: 0x00072a30 PrepareCrashAftermathPage
// Makes the results screen (g_screenMgr.m_crashAftermath) current (phase 2), opens the fader and the prompt
// widgets, shows the caption for the local result (a second one in split screen) and clears the row
// queue.
bool __stdcall PrepareCrashAftermathPage(void *screen)
{
    CRowQueue *rows = Q(screen);
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    rows->splitScreen = g_session && (void *)g_session == (void *)&g_game.crashSetup2P;

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int layer = FeFaderBegin(&fader, 8);
    (void)layer;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.LayPattern();
    }
    g_widgetMgr.m_prompts.Prepare(0x10, 3);
    g_widgetMgr.m_promptBar.Refresh();

    int textOffset;
    CModeBoolView38 *mode;
    bool hasMode = false;
    if (g_session && (mode = (CModeBoolView38 *)g_session->m_mode) != 0)
        hasMode = mode->IsTurnBased();
    if (hasMode)
        textOffset = g_turnBasedChallenge.m_race;
    else
        textOffset = 0;
    if (rows->splitScreen) {
        textOffset *= 2;
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[0x2F4 + textOffset], g_textBank->strings[0x2F5 + textOffset]);
    } else
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[0x2F4 + textOffset], 0);

    rows->m_170 = -1.0f;
    rows->phase = 0;
    rows->started = false;
    rows->m_179 = 0;
    int *row = rows->arg;               // then value
    int *pos = rows->limit;
    for (int player = 2; player != 0; player--) {
        pos[-2] = 0;                    // rows->pos
        pos[0] = 0;
        int *cells = row;
        for (int j = 0; j < 29; j++)
            cells[j] = 0;
        pos++;
        row += 29;
    }
    int *kind = rows->kind;
    for (int j = 0; j < 29; j++)
        kind[j] = 0x15;
    rows->next = 0;
    rows->count = 0;
    return true;
}

#define g_secondCrashScore IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118

static inline int *Kind(void *s)  { return Q(s)->kind; }
static inline int *Arg(void *s)   { return Q(s)->arg; }
static inline int *Value(void *s) { return Q(s)->value; }
typedef int RowColumn[29];              // Kind, Arg and Value are columns [0..2] of one table at +0x04
static inline RowColumn *Columns(void *s) { return (RowColumn *)Q(s)->kind; }

// TallyStartRow 0xB5D80 (widgets/crashtallysprites) is declared in frontend/crashtally.h.

bool FlowsPaused();                     // 0x167DC0
struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };
#define g_localCrashPickups IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 racer 0's crash pickups (g_raceState.racerPool[0] + 0x1764); racer 1's at +0x27E0

// FUNCTION: 0x00072cc0 ?Update@CB3CrashAftermathPage@@UAEXXZ
// Per-frame update of the results screen: a pad press skips ahead to the last rows; while waiting it
// starts the row play-out, then steps the tally rows until they are done.
void CB3CrashAftermathPage::Update()
{
    CRowQueue *rows = Q(this);
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (rows->phase == 1 && player->m_accept != 0 && rows->next < rows->count - 2) {
        rows->next = rows->count - 2;
        g_widgetMgr.m_aftermath.ResetTally();
        g_widgetMgr.m_aftermath.FreeRows();
        int firstRow = g_localCrashScore;
        rows->pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstRow, false);
        if (rows->splitScreen) {
            int secondRow = g_raceState.racerPool[1].progress.finalScore.crashTotal;
            rows->pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondRow, true);
        }
    }
    switch (rows->phase) {
    case 0: {
        if (player->m_accept != 0)
            rows->started = true;
        if (!rows->started && !FlowsPaused()) {
            UpdateCrashScore();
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
        if (g_onlineStage) {
            rows->phase = 2;
            return;
        }
        rows->phase = 1;
        rows->started = false;
        int firstRacer, secondRacer;
        if (g_breakerState.m_scoreStealer) {
            firstRacer = 1;
            secondRacer = 0;
        } else {
            firstRacer = 0;
            secondRacer = 1;
        }
        int firstRow = g_raceState.racerPool[firstRacer].progress.finalScore.crashDamage;
        rows->pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstRow, false);
        if (rows->splitScreen) {
            int secondRow = g_raceState.racerPool[secondRacer].progress.finalScore.crashDamage;
            rows->pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondRow, true);
        }
        g_widgetMgr.m_aftermath.Open();
        QueueRows();
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x19, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x19, 0);
        break;
    }
    case 1:
        if (StartNextRow())
            rows->phase = 2;
        break;
    case 2:
        if (!rows->started) {
            g_feFade.m_result = 0x40;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            g_widgetMgr.m_aftermath.ResetTally();
            rows->started = true;
        }
        break;
    }
}

// FUNCTION: 0x00072f50
// Counts each player's shown number up towards its target, at a pace that depends on what is left.
void CB3CrashAftermathPage::UpdateCrashScore()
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
            g_widgetMgr.m_helpBar.SetAmount(q->pos[i], i == 1);
        }
    }
}

// FUNCTION: 0x00072fe0
// Starts the next queued row once the last one's time is over; true when all have been shown.
bool CB3CrashAftermathPage::StartNextRow()
{
    CRowQueue *q = Q(this);
    if (q->count) {
        // The order of the two terms must stay.
        float t = g_widgetMgr.m_aftermath.m_stepStart + g_widgetMgr.m_aftermath.m_stepDuration;
        if (g_audioTime > t) {
            unsigned char i = q->next;
            if (i >= q->count) {
                g_widgetMgr.m_aftermath.ResetTally();
                g_widgetMgr.m_aftermath.Release();
                return true;
            }
            TallyStartRow(Kind(this)[i], &g_widgetMgr.m_aftermath, Arg(this)[i], Value(this)[i]);
            q->next++;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x00073060
// Queues the result rows of the screen: the crash-breaker awards (when any were earned), the
// per-player takedown rows, then the mode's closing rows.
void CB3CrashAftermathPage::QueueRows()
{
    CRowQueue *queue = Q(this);
    queue->count = 0;
    queue->next = 0;
    int numPlayers = (queue->splitScreen != 0) + 1;
    unsigned char totalAwards = 0;
    for (int i = 0; i < numPlayers; i++)
        totalAwards += g_breakerState.m_numCashBonuses[g_raceState.racerPool[i].progress.slot];
    if (totalAwards > 0) {
        Kind(this)[queue->count] = 0;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        QueueCrashBreakerRows();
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
        unsigned char flags = racer->progress.finalScore.crashPickups;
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
        QueueTakedownRows(anyFlag8);
        Kind(this)[queue->count] = 2;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    CLink *session = (CLink *)g_session;
    if (queue->splitScreen) {
        if (session->mode->IsCrashBattle()) {
            QueueTwoPlayerRows(anyFlag8);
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
            QueueSeriesRow();
    }
    Kind(this)[queue->count] = 2;
    Arg(this)[queue->count] = 0;
    Value(this)[queue->count] = 0;
    queue->count++;
}

// FUNCTION: 0x000732e0 ?QueueCrashBreakerRows@CB3CrashAftermathPage@@QAEXXZ
// Queues the crash-breaker award rows: one header row per award of the player with the most awards
// (kind 3), then as many rows (kind 4, or 5 in split screen), whose arguments are each player's
// award kinds (player 0 in the arg column, player 1 in the value column).
void CB3CrashAftermathPage::QueueCrashBreakerRows()
{
    CRowQueue *queue = Q(this);
    int numPlayers = (queue->splitScreen != 0) + 1;
    unsigned char headerStart = queue->count;
    unsigned char maxAwards = 0;
    for (int player = 0; player < numPlayers; player++) {
        unsigned char awardCount = g_breakerState.m_numCashBonuses[g_raceState.racerPool[player].progress.slot];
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
            switch (g_breakerState.m_cashBonuses[slot][award]) {
            case 1 :
                if (!shownBonus && g_breakerState.m_breakerUsed[slot]) {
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
    return g_raceState.racerPool[i].progress.finalScore.crashPickups;
}

// What a player's crash pickups do to the total: 4 = half, 5 = twice, 6 = four times, 9 = nothing. In a game of two
// against each other (`m`) the pickups `c` of the other player count too.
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

// One player's row entry `a` (must be a byte): kind / argument / value.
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

// FUNCTION: 0x00073490 ?QueueTakedownRows@CB3CrashAftermathPage@@QAEX_N@Z
// The name misleads: queues a row for each crash pickup a player collected (twice, four times, half), then the rows of
// the multiplier that comes out of them (kinds 0xB, 0xC, 3, 0xD). With `flag` (a score stealer was picked up) the two
// players change places.
// The equal SetRowArg calls in both arms of the split-screen test must stay.
void CB3CrashAftermathPage::QueueTakedownRows(bool flag)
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
        const unsigned char &f = (&g_localCrashPickups)[p * 0x27e0];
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
            f = (i == 0) ? (&g_localCrashPickups)[0x27e0] : g_localCrashPickups;
        else
            f = (&g_localCrashPickups)[i * 0x27e0];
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
    unsigned char flagsA = (&g_localCrashPickups)[idxA * 0x27e0];
    unsigned char flagsB;
    if (q->splitScreen)
        flagsB = (&g_localCrashPickups)[idxB * 0x27e0];
    else
        flagsB = 0;
    bool m = g_breakerState.m_cooperative;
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
        rb = RowArg(PickRow((&g_localCrashPickups)[idxB * 0x27e0], (&g_localCrashPickups)[idxA * 0x27e0], m));
    }
    CB3StageLogic *mode = ((CLink *)g_session)->mode;     // must be read before the split-screen test (0x737A7)
    if (q->splitScreen && mode->IsCooperative()) {
        Kind(this)[q->count] = 0xB;
        if (ra == 0 && rb == 0) {
            unsigned char f0 = (&g_localCrashPickups)[0];
            Arg(this)[q->count] = (f0 & 1) ? 7 : (f0 & 4) ? 6 : (f0 & 2) ? 5 : 0;
            int value;
            if (!q->splitScreen) {
                value = 0;
            } else {
                unsigned char f1 = (&g_localCrashPickups)[0x27e0];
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
// Queues the closing row of a series event (kind 0x11), by the first racer's result; none for result 4.
void CB3CrashAftermathPage::QueueSeriesRow()
{
    CRowQueue *q = Q(this);
    switch (g_raceState.racerPool[0].progress.finalScore.crashMedal) {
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
// Queues the closing rows of a two-player event: the last one (kind 0x12) says which of the two earned
// more, or that they are level. Each of the three arms must store Arg and Value itself.
void CB3CrashAftermathPage::QueueTwoPlayerRows(bool flag)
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
    int mine = g_localCrashScore;
    int other = g_secondCrashScore;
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
