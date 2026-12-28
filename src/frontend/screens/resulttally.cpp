// The screen right after a crash event that counts up what it earned (g_screenMgr+0xD90), for one player or two on one console:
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
#include "fx/screenflash.h"
#include "game/b3game.h"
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
#include "frontend/frontendrequest.h"   // CRASHFACTOR_
#include "core/textbank.h"

// The file's own constants, in the game's order.
const float krScoreCountSeconds = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants193(float r) { return r * krPopupWidth; }

// Restarts the full-screen fader in `style` on its two layers. The layers must be read from g_widgetMgr.m_background, not
// through `w`.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_loadingShown = g_feFade.m_loading;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[upperLayer].mode = 16;
    g_feFade.m_texDict.m_layers[lowerLayer].mode = 8;
    return layer;
}

// CB3CrashAftermathPage's fields: the queue of the rows that the screen shows one after the other. A row has a kind and one
// or two figures.
struct CRowQueue
{
    void *vptr;
    int  kind[29];                      // +0x004 TALLYSTEP_
    int  arg[29];                       // +0x078 TALLYAWARD_ of the first player
    int  value[29];                     // +0x0EC and of the second
    int  pos[2];                        // +0x160 PHASE_SCORE: the amount each player's bar shows
    int  limit[2];                      // +0x168 and the amount it counts up to
    float m_170;                        // +0x170 -1 at the start, no reader found
    unsigned char count;                // +0x174 rows queued
    unsigned char next;                 // +0x175 next row to start
    unsigned char phase;                // +0x176 PHASE_
    enum { PHASE_SCORE = 0, PHASE_ROWS = 1, PHASE_DONE = 2 };   // the crash score still counts up, the rows are shown, leaving
    bool started;                       // +0x177 PHASE_SCORE: accept was pressed; PHASE_DONE: the screen is being left
    char splitScreen;                   // +0x178 (not a bool: 0x72A30 sets it with byte moves)
    char m_179;                         // +0x179 no reader found
};
static inline CRowQueue *Q(void *s) { return (CRowQueue *)s; }

// FUNCTION: 0x00072a30 PrepareCrashAftermathPage
// Makes the results screen (g_screenMgr.m_crashAftermath) current, opens the fader and the prompt
// widgets, shows the score bar with the player's name (both names in split screen) and clears the row queue.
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
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    rows->splitScreen = g_session && g_session == &g_special;

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int layer = FeFaderBegin(&fader, 8);
    (void)layer;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.LayPattern();
    }
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();

    // The names over the score: of the player whose turn it is, or of the pair.
    int textOffset;
    CB3StageLogic *mode;
    bool turnBased = false;
    if (g_session && (mode = g_session->mode) != 0)
        turnBased = mode->IsTurnBased();
    if (turnBased)
        textOffset = g_turnBasedChallenge.m_player;
    else
        textOffset = 0;
    if (rows->splitScreen) {
        textOffset *= 2;
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[TEXT_PLAYER1 + textOffset], g_textBank->strings[TEXT_PLAYER2 + textOffset]);
    } else
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[TEXT_PLAYER1 + textOffset], 0);

    // Clears the queue.
    rows->m_170 = -1.0f;
    rows->phase = CRowQueue::PHASE_SCORE;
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
        kind[j] = TALLYSTEP_NONE;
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

bool AftermathReached();                     // 0x167DC0
struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is the screen flash)
#define g_localCrashPickups IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 racer 0's crash pickups (g_raceState.racerPool[0] + 0x1764); racer 1's at +0x27E0

// FUNCTION: 0x00072cc0 ?Update@CB3CrashAftermathPage@@UAEXXZ
// Per-frame update of the results screen. First the crash score still counts up; accept, or the pause of the flows, ends
// that with a white flash. Then the rows are shown one by one; accept skips to the last two. Then the screen is left.
void CB3CrashAftermathPage::Update()
{
    CRowQueue *rows = Q(this);
    CPad *player = &g_onlinePlayers[g_onlineActivePlayer];
    // Accept skips the rows: the bars show the final amounts at once.
    if (rows->phase == CRowQueue::PHASE_ROWS &&player->menu.rep[kMenuAccept].pressed != 0 && rows->next < rows->count - 2) {
        rows->next = rows->count - 2;
        g_widgetMgr.m_aftermath.ResetTally();
        g_widgetMgr.m_aftermath.FreeRows();
        int firstAmount = g_localCrashScore;
        rows->pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstAmount, false);
        if (rows->splitScreen) {
            int secondAmount = g_raceState.racerPool[1].progress.finalScore.crashTotal;
            rows->pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondAmount, true);
        }
    }
    switch (rows->phase) {
    case CRowQueue::PHASE_SCORE: {
        if (player->menu.rep[kMenuAccept].pressed != 0)
            rows->started = true;
        if (!rows->started && !AftermathReached()) {
            UpdateCrashScore();
            return;
        }
        // a white flash; the rows begin when it is at its brightest
        CScreenFlash *flash = (CScreenFlash *)&g_effectsManager;
        if (flash->m_mode == CScreenFlash::FLASH_NONE) {
            flash->m_time = 0.0f;
            flash->m_mode = CScreenFlash::FLASH_WHITE;
            flash->m_duration = 0.5f;
            return;
        }
        if (flash->m_mode == CScreenFlash::FLASH_WHITE && !(flash->m_time > flash->m_duration * 0.5f))
            return;
        if (g_onlineStage) {
            rows->phase = CRowQueue::PHASE_DONE;
            return;
        }
        // The bars begin with the damage alone; a stolen score still stands at its first owner.
        rows->phase = CRowQueue::PHASE_ROWS;
        rows->started = false;
        int firstRacer, secondRacer;
        if (g_breakerState.m_scoreStealer) {
            firstRacer = 1;
            secondRacer = 0;
        } else {
            firstRacer = 0;
            secondRacer = 1;
        }
        int firstAmount = g_raceState.racerPool[firstRacer].progress.finalScore.crashDamage;
        rows->pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstAmount, false);
        if (rows->splitScreen) {
            int secondAmount = g_raceState.racerPool[secondRacer].progress.finalScore.crashDamage;
            rows->pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondAmount, true);
        }
        g_widgetMgr.m_aftermath.Open();
        QueueRows();
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x19, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x19, 0);
        break;
    }
    case CRowQueue::PHASE_ROWS:
        if (StartNextRow())
            rows->phase = CRowQueue::PHASE_DONE;
        break;
    case CRowQueue::PHASE_DONE:
        if (!rows->started) {
            g_feFade.m_result = CFeFade::RESULT_TALLY_DONE;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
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
    CRowQueue *queue = Q(this);
    float rate = g_timeStep;
    int numPlayers = (queue->splitScreen != 0) + 1;
    for (int i = 0; i < numPlayers; i++) {
        int cur = queue->pos[i];
        int limit = queue->limit[i];
        int step = (int)((float)(limit - cur) / (krScoreCountSeconds / rate));
        if (step > 0) {
            queue->pos[i] = cur + step;
            if (queue->pos[i] > limit)
                queue->pos[i] = limit;
            g_widgetMgr.m_helpBar.SetAmount(queue->pos[i], i == 1);
        }
    }
}

// FUNCTION: 0x00072fe0
// Starts the next queued row once the last one's time is over; true when all have been shown.
bool CB3CrashAftermathPage::StartNextRow()
{
    CRowQueue *queue = Q(this);
    if (queue->count) {
        // The order of the two terms must stay.
        float stepEnd = g_widgetMgr.m_aftermath.m_stepStart + g_widgetMgr.m_aftermath.m_stepDuration;
        if (g_audioTime > stepEnd) {
            unsigned char i = queue->next;
            if (i >= queue->count) {
                g_widgetMgr.m_aftermath.ResetTally();
                g_widgetMgr.m_aftermath.Release();
                return true;
            }
            TallyStartRow(Kind(this)[i], &g_widgetMgr.m_aftermath, Arg(this)[i], Value(this)[i]);
            queue->next++;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x00073060
// Queues the result rows of the screen (TALLYSTEP_, frontend/crashtally.h): the cash bonuses
// (when any were earned), the multipliers picked up, then the mode's closing rows.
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
        Kind(this)[queue->count] = TALLYSTEP_CASH_BONUS;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        QueueCashBonusRows();
        Kind(this)[queue->count] = TALLYSTEP_PAUSE;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Kind(this)[queue->count] = TALLYSTEP_PAY_BONUSES;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    // The multipliers, and whether a score was stolen.
    bool anyMultipliers = false;
    bool scoreStolen = false;
    CRacer *racer = g_raceState.racerPool;
    for (int i = 0; i < numPlayers; i++) {
        unsigned char flags = racer->progress.finalScore.crashPickups;
        int numSet = 0;
        if (flags & CRASHPICKUP_HALF)
            numSet++;
        if (flags & CRASHPICKUP_FOUR_TIMES)
            numSet++;
        if (flags & CRASHPICKUP_DOUBLE)
            numSet++;
        if (numSet > 0)
            anyMultipliers = true;
        if (flags & CRASHPICKUP_STEALER)
            scoreStolen = true;
        racer++;
    }
    if (anyMultipliers) {
        Kind(this)[queue->count] = TALLYSTEP_MULTIPLIER;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        QueueMultiplierRows(scoreStolen);
        Kind(this)[queue->count] = TALLYSTEP_LONG_PAUSE;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    // The end: who has won, the total of the pair, or the player's total and the medal of the World Tour.
    CStageBase *session = g_session;
    if (queue->splitScreen) {
        if (session->mode->IsCrashBattle()) {
            QueueTwoPlayerRows(scoreStolen);
        } else {
            Kind(this)[queue->count] = TALLYSTEP_COMBINED_TOTAL;
            Arg(this)[queue->count] = 0;
            Value(this)[queue->count] = 0;
            queue->count++;
        }
    } else {
        Kind(this)[queue->count] = TALLYSTEP_TOTAL;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        if ((void *)session->owner == (void *)&g_game.series)
            QueueMedalRow();
    }
    Kind(this)[queue->count] = TALLYSTEP_LONG_PAUSE;
    Arg(this)[queue->count] = 0;
    Value(this)[queue->count] = 0;
    queue->count++;
}

// FUNCTION: 0x000732e0 ?QueueCashBonusRows@CB3CrashAftermathPage@@QAEXXZ
// Queues the rows of the cash bonuses: one with the icon per bonus of the player who has most of them, then as
// many that count its points. Their arguments are each player's kinds of bonus (player 0 in
// the arg column, player 1 in the value column).
void CB3CrashAftermathPage::QueueCashBonusRows()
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
        Kind(this)[queue->count] = TALLYSTEP_ADD_ICONS;
        queue->count++;
    }
    for (int row = 0; row < maxAwards; row++) {
        if (queue->splitScreen) {
            Kind(this)[queue->count] = TALLYSTEP_COUNT_BOTH;
        } else {
            Kind(this)[queue->count] = TALLYSTEP_COUNT_ONE;
        }
        queue->count++;
    }
    // Each player's bonuses, in both sets of rows. The first of 5000 is the crashbreaker's if the player has used it.
    for (int player = 0; player < numPlayers; player++) {
        CRacer *racer = &g_raceState.racerPool[player];
        int slot = racer->progress.slot;
        int column = player * 29;
        bool shownBonus = false;
        for (int award = 0; award < maxAwards; award++) {
            switch (g_breakerState.m_cashBonuses[slot][award]) {
            case TALLYAWARD_5000 :
                if (!shownBonus && g_breakerState.m_breakerUsed[slot]) {
                    Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = TALLYAWARD_CRASHBREAKER;
                    shownBonus = true;
                } else {
                    Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = TALLYAWARD_5000;
                }
                break;
            case TALLYAWARD_10000 :
                Arg(this)[column + detailStart + award] = Arg(this)[column + headerStart + award] = TALLYAWARD_10000;
                break;
            case TALLYAWARD_20000 :
                Arg(this)[column + headerStart + award] = TALLYAWARD_20000;
                Arg(this)[column + detailStart + award] = TALLYAWARD_20000;
                break;
            default :
                Arg(this)[column + headerStart + award] = TALLYAWARD_NONE;
                Arg(this)[column + detailStart + award] = TALLYAWARD_NONE;
                break;
            }
        }
    }
}

static __forceinline unsigned char RacerFlags(int i)
{
    return g_raceState.racerPool[i].progress.finalScore.crashPickups;
}

// What a player's crash pickups do to the total, CRASHFACTOR_. In a cooperative game the pickups `partners` of the other
// player count too: the heartbreaker of either, the others only when both have them.
static __forceinline int PickRow(unsigned char own, unsigned char partners, bool cooperative)
{
    if (own & CRASHPICKUP_HALF)
        return CRASHFACTOR_HALF;
    if (cooperative) {
        if (partners & CRASHPICKUP_HALF)
            return CRASHFACTOR_HALF;
        if ((own & CRASHPICKUP_FOUR_TIMES) && (partners & CRASHPICKUP_FOUR_TIMES))
            return CRASHFACTOR_FOUR;
        if ((own & CRASHPICKUP_DOUBLE) && (partners & CRASHPICKUP_DOUBLE))
            return CRASHFACTOR_DOUBLE;
        return CRASHFACTOR_NONE;
    }
    if (own & CRASHPICKUP_FOUR_TIMES)
        return CRASHFACTOR_FOUR;
    return (own & CRASHPICKUP_DOUBLE) == CRASHPICKUP_DOUBLE ? CRASHFACTOR_DOUBLE : CRASHFACTOR_NONE;
}

static __forceinline int RowArg(int pick)
{
    switch (pick) {
    case CRASHFACTOR_HALF: return TALLYAWARD_HEARTBREAKER;
    case CRASHFACTOR_DOUBLE: return TALLYAWARD_DOUBLE;
    case CRASHFACTOR_FOUR: return TALLYAWARD_FOUR_TIMES;
    }
    return TALLYAWARD_NONE;
}

// One player's row `entry` (must be a byte): kind / argument / value.
static __forceinline void SetRowArg(void *s, int player, unsigned char entry, int start, int award)
{
    Arg(s)[entry + start + player * 29] = award;
}

static __forceinline void SetRow(void *s, unsigned char entry, int start, int kind, int arg)
{
    Kind(s)[entry + start] = kind;
    Arg(s)[entry + start] = arg;
}

static __forceinline void SetRowAll(void *s, unsigned char entry, int start, int kind, int arg, int value)
{
    Kind(s)[entry + start] = kind;
    Arg(s)[entry + start] = arg;
    Value(s)[entry + start] = value;
}

// FUNCTION: 0x00073490 ?QueueMultiplierRows@CB3CrashAftermathPage@@QAEX_N@Z
// Queues a row for each crash pickup a player collected (twice, four times, half), then the rows of
// the multiplier that comes out of them. With `scoreStolen` (a score stealer was picked up) the two
// players change places.
// The equal SetRowArg calls in both arms of the split-screen test must stay.
void CB3CrashAftermathPage::QueueMultiplierRows(bool scoreStolen)
{
    CRowQueue *queue = Q(this);
    int players, rowKind;
    if (queue->splitScreen) {
        players = 2;
        rowKind = TALLYSTEP_ICON_PAIR;
    } else {
        players = 1;
        rowKind = TALLYSTEP_ICON;
    }
    // As many rows as the player with the most multipliers has.
    unsigned char start = queue->count;
    int most = 0;
    for (int p = 0; p < players; p++) {
        const unsigned char &pickups = (&g_localCrashPickups)[p * 0x27e0];
        int count = 0;
        if (pickups & CRASHPICKUP_HALF)
            count++;
        if (pickups & CRASHPICKUP_FOUR_TIMES)
            count++;
        if (pickups & CRASHPICKUP_DOUBLE)
            count++;
        most = count > most ? count : most;
    }
    for (int j = 0; j < most; j++)
        Kind(this)[j + start] = rowKind;
    // Each player's icons; the heartbreaker comes last, after a pause and before its banner.
    unsigned char entry;                // within the player's rows
    bool anyHeartbreaker = false;
    for (int i = 0; i < players; i++) {
        entry = 0;
        unsigned char pickups;
        if (scoreStolen)
            pickups = (i == 0) ? (&g_localCrashPickups)[0x27e0] : g_localCrashPickups;
        else
            pickups = (&g_localCrashPickups)[i * 0x27e0];
        if (pickups & CRASHPICKUP_DOUBLE) {
            SetRowArg(this, i, entry++, start, TALLYAWARD_DOUBLE);
        }
        if (pickups & CRASHPICKUP_FOUR_TIMES) {
            SetRowArg(this, i, entry++, start, TALLYAWARD_FOUR_TIMES);
        }
        if (pickups & CRASHPICKUP_HALF) {
            SetRow(this, entry++, start, TALLYSTEP_LONG_PAUSE, 0);
            if (queue->splitScreen) {
                Kind(this)[entry + start] = TALLYSTEP_ICON_PAIR;
                SetRowArg(this, i, entry++, start, TALLYAWARD_HEARTBREAKER);
            } else {
                Kind(this)[entry + start] = TALLYSTEP_ICON;
                SetRowArg(this, i, entry++, start, TALLYAWARD_HEARTBREAKER);
            }
            SetRowAll(this, entry, start, TALLYSTEP_HEARTBREAKER, 0, 0);
            anyHeartbreaker = true;
        }
    }
    queue->count = queue->count + most;
    if (anyHeartbreaker)
        queue->count = queue->count + 2;
    // The one multiplier that counts for each player.
    int firstPlayer, secondPlayer;
    if (scoreStolen) {
        firstPlayer = 1;
        secondPlayer = 0;
    } else {
        firstPlayer = 0;
        secondPlayer = 1;
    }
    unsigned char firstPickups = (&g_localCrashPickups)[firstPlayer * 0x27e0];
    unsigned char secondPickups;
    if (queue->splitScreen)
        secondPickups = (&g_localCrashPickups)[secondPlayer * 0x27e0];
    else
        secondPickups = 0;
    bool cooperative = g_breakerState.m_cooperative;
    int firstAward =RowArg(PickRow(firstPickups, secondPickups, cooperative));
    int secondAward;
    if (!queue->splitScreen) {
        secondAward = 0;
    } else {
        // The game picks the two player indices again here.
        if (scoreStolen) {
            secondPlayer = 0;
            firstPlayer = 1;
        } else {
            secondPlayer = 1;
            firstPlayer = 0;
        }
        secondAward = RowArg(PickRow((&g_localCrashPickups)[secondPlayer * 0x27e0], (&g_localCrashPickups)[firstPlayer * 0x27e0], cooperative));
    }
    // A pair that plays together: the two icons meet, and count only when they are equal.
    CB3StageLogic *mode = g_session->mode;     // must be read before the split-screen test (0x737A7)
    if (queue->splitScreen && mode->IsCooperative()) {
        Kind(this)[queue->count] = TALLYSTEP_PAIR_MEETS;
        if (firstAward == 0 && secondAward == 0) {
            unsigned char pickups1 = (&g_localCrashPickups)[0];
            Arg(this)[queue->count] = (pickups1 & CRASHPICKUP_HALF) ? TALLYAWARD_HEARTBREAKER : (pickups1 & CRASHPICKUP_FOUR_TIMES) ? TALLYAWARD_FOUR_TIMES : (pickups1 & CRASHPICKUP_DOUBLE) ? TALLYAWARD_DOUBLE : TALLYAWARD_NONE;
            int value;
            if (!queue->splitScreen) {
                value = 0;
            } else {
                unsigned char pickups2 = (&g_localCrashPickups)[0x27e0];
                value = (pickups2 & CRASHPICKUP_HALF) ? TALLYAWARD_HEARTBREAKER : (pickups2 & CRASHPICKUP_FOUR_TIMES) ? TALLYAWARD_FOUR_TIMES : (pickups2 & CRASHPICKUP_DOUBLE) ? TALLYAWARD_DOUBLE : TALLYAWARD_NONE;
            }
            Value(this)[queue->count] = value;
        } else {
            Arg(this)[queue->count] = firstAward;
            Value(this)[queue->count] = secondAward;
        }
        queue->count++;
        Kind(this)[queue->count] = TALLYSTEP_PAIR_RESULT;
        Arg(this)[queue->count] = firstAward;
        Value(this)[queue->count] = secondAward;
        queue->count++;
    }
    // The multiplied amount goes into the money bars.
    if (firstAward != 0 || secondAward != 0) {
        Kind(this)[queue->count] = TALLYSTEP_ADD_ICONS;
        Arg(this)[queue->count] = firstAward;
        Value(this)[queue->count] = secondAward;
        queue->count++;
        Kind(this)[queue->count] = TALLYSTEP_PAY_MULTIPLIED;
        Arg(this)[queue->count] = firstAward;
        Value(this)[queue->count] = secondAward;
        queue->count++;
    }
}

// FUNCTION: 0x00073950
// Queues the row with the medal of a world tour event; none without a medal.
void CB3CrashAftermathPage::QueueMedalRow()
{
    CRowQueue *queue = Q(this);
    switch (g_raceState.racerPool[0].progress.finalScore.crashMedal) {
    case MEDAL_BRONZE:
        Kind(this)[queue->count] = TALLYSTEP_MEDAL;
        Arg(this)[queue->count] = TALLYAWARD_BRONZE;
        break;
    case MEDAL_SILVER:
        Kind(this)[queue->count] = TALLYSTEP_MEDAL;
        Arg(this)[queue->count] = TALLYAWARD_SILVER;
        break;
    case MEDAL_GOLD:
        Kind(this)[queue->count] = TALLYSTEP_MEDAL;
        Arg(this)[queue->count] = TALLYAWARD_GOLD;
        break;
    case MEDAL_NONE:
        return;
    }
    Value(this)[queue->count] = 0;
    queue->count++;
}

// FUNCTION: 0x000739f0
// Queues the closing rows of a two-player event: the three of a stolen score, then the one that says which of the two earned
// more, or that they are level. Each of the three arms must store Arg and Value itself.
void CB3CrashAftermathPage::QueueTwoPlayerRows(bool scoreStolen)
{
    CRowQueue *queue = Q(this);
    if (scoreStolen) {
        Kind(this)[queue->count] = TALLYSTEP_STEALER;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Kind(this)[queue->count] = TALLYSTEP_STEALER_DROPS;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
        Kind(this)[queue->count] = TALLYSTEP_SWAP_SCORES;
        Arg(this)[queue->count] = 0;
        Value(this)[queue->count] = 0;
        queue->count++;
    }
    int mine = g_localCrashScore;
    int other = g_secondCrashScore;
    Kind(this)[queue->count] = TALLYSTEP_WINNER;
    if (mine == other) {
        Arg(this)[queue->count] = TALLYAWARD_DRAW;
        Value(this)[queue->count] = TALLYAWARD_DRAW;
    } else if (mine > other) {
        Arg(this)[queue->count] = TALLYAWARD_PLAYER1_WINS;
        Value(this)[queue->count] = TALLYAWARD_PLAYER1_WINS;
    } else {
        Arg(this)[queue->count] = TALLYAWARD_PLAYER2_WINS;
        Value(this)[queue->count] = TALLYAWARD_PLAYER2_WINS;
    }
    queue->count++;
}
