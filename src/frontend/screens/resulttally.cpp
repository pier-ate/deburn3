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
#include "gamemodes/onlinemodeglobals.h"
#include "fx/fxtypes.h"
#include "fx/screenflash.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "vehicle/snapshotbuffer.h"
#include "frontend/fescreen.h"
#include "core/conv.h"
#include "frontend/online/lobbypage.h"                  // g_pads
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
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    return layer;
}

// FUNCTION: 0x00072a30 PrepareCrashAftermathPage
// Makes the results screen (g_screenMgr.m_crashAftermath) current, opens the fader and the prompt
// widgets, shows the score bar with the player's name (both names in split screen) and clears the row queue.
bool __stdcall PrepareCrashAftermathPage(CB3CrashAftermathPage *screen)
{
    CB3CrashAftermathPage *page = screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    page->m_splitScreen = g_session && g_session == &g_splitScreenStage;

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
    if (page->m_splitScreen) {
        textOffset *= 2;
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[TEXT_PLAYER1 + textOffset], g_textBank->strings[TEXT_PLAYER2 + textOffset]);
    } else
        g_widgetMgr.m_helpBar.CrashScorePrepare(g_textBank->strings[TEXT_PLAYER1 + textOffset], 0);

    // Clears the queue.
    page->m_170 = -1.0f;
    page->m_phase = CB3CrashAftermathPage::PHASE_SCORE;
    page->m_started = false;
    page->m_179 = 0;
    int *row = page->m_arg;             // then m_value
    int *pos = page->m_limit;
    for (int player = 2; player != 0; player--) {
        pos[-2] = 0;                    // m_pos
        pos[0] = 0;
        int *cells = row;
        for (int j = 0; j < CB3CrashAftermathPage::ROWS; j++)
            cells[j] = 0;
        pos++;
        row += CB3CrashAftermathPage::ROWS;
    }
    int *kind = page->m_kind;
    for (int j = 0; j < CB3CrashAftermathPage::ROWS; j++)
        kind[j] = TALLYSTEP_NONE;
    page->m_next = 0;
    page->m_count = 0;
    return true;
}

#define g_secondCrashScore IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118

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
    CPad *player = &g_pads[g_padOfPlayer1];
    // Accept skips the rows: the bars show the final amounts at once.
    if (m_phase == PHASE_ROWS && player->menu.rep[kMenuAccept].pressed != 0 && m_next < m_count - 2) {
        m_next = m_count - 2;
        g_widgetMgr.m_aftermath.ResetTally();
        g_widgetMgr.m_aftermath.FreeRows();
        int firstAmount = g_localCrashScore;
        m_pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstAmount, false);
        if (m_splitScreen) {
            int secondAmount = g_raceState.racerPool[1].progress.finalScore.crashTotal;
            m_pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondAmount, true);
        }
    }
    switch (m_phase) {
    case PHASE_SCORE: {
        if (player->menu.rep[kMenuAccept].pressed != 0)
            m_started = true;
        if (!m_started && !AftermathReached()) {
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
            m_phase = PHASE_DONE;
            return;
        }
        // The bars begin with the damage alone; a stolen score still stands at its first owner.
        m_phase = PHASE_ROWS;
        m_started = false;
        int firstRacer, secondRacer;
        if (g_crashScore.m_scoreStealer) {
            firstRacer = 1;
            secondRacer = 0;
        } else {
            firstRacer = 0;
            secondRacer = 1;
        }
        int firstAmount = g_raceState.racerPool[firstRacer].progress.finalScore.crashDamage;
        m_pos[0] = 0;
        g_widgetMgr.m_helpBar.SetAmount(firstAmount, false);
        if (m_splitScreen) {
            int secondAmount = g_raceState.racerPool[secondRacer].progress.finalScore.crashDamage;
            m_pos[1] = 0;
            g_widgetMgr.m_helpBar.SetAmount(secondAmount, true);
        }
        g_widgetMgr.m_aftermath.Open();
        QueueRows();
        // 0x19: the cameras go behind the largest group of wrecks (race/crashmodecamerastate.cpp)
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x19, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x19, 0);
        break;
    }
    case PHASE_ROWS:
        if (StartNextRow())
            m_phase = PHASE_DONE;
        break;
    case PHASE_DONE:
        if (!m_started) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_TALLY_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            g_widgetMgr.m_aftermath.ResetTally();
            m_started = true;
        }
        break;
    }
}

// FUNCTION: 0x00072f50
// Counts each player's shown number up towards its target, at a pace that depends on what is left.
void CB3CrashAftermathPage::UpdateCrashScore()
{
    float rate = g_timeStep;
    int numPlayers = (m_splitScreen != 0) + 1;
    for (int i = 0; i < numPlayers; i++) {
        int cur = m_pos[i];
        int limit = m_limit[i];
        int step = (int)((float)(limit - cur) / (krScoreCountSeconds / rate));
        if (step > 0) {
            m_pos[i] = cur + step;
            if (m_pos[i] > limit)
                m_pos[i] = limit;
            g_widgetMgr.m_helpBar.SetAmount(m_pos[i], i == 1);
        }
    }
}

// FUNCTION: 0x00072fe0
// Starts the next queued row once the last one's time is over; true when all have been shown.
bool CB3CrashAftermathPage::StartNextRow()
{
    if (m_count) {
        // The order of the two terms must stay.
        float stepEnd = g_widgetMgr.m_aftermath.m_stepStart + g_widgetMgr.m_aftermath.m_stepDuration;
        if (g_audioTime > stepEnd) {
            unsigned char i = m_next;
            if (i >= m_count) {
                g_widgetMgr.m_aftermath.ResetTally();
                g_widgetMgr.m_aftermath.Release();
                return true;
            }
            TallyStartRow(m_kind[i], &g_widgetMgr.m_aftermath, m_arg[i], m_value[i]);
            m_next++;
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
    m_count = 0;
    m_next = 0;
    int numPlayers = (m_splitScreen != 0) + 1;
    unsigned char totalAwards = 0;
    for (int i = 0; i < numPlayers; i++)
        totalAwards += g_crashScore.m_numCashBonuses[g_raceState.racerPool[i].progress.slot];
    if (totalAwards > 0) {
        m_kind[m_count] = TALLYSTEP_CASH_BONUS;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        QueueCashBonusRows();
        m_kind[m_count] = TALLYSTEP_PAUSE;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        m_kind[m_count] = TALLYSTEP_PAY_BONUSES;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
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
        m_kind[m_count] = TALLYSTEP_MULTIPLIER;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        QueueMultiplierRows(scoreStolen);
        m_kind[m_count] = TALLYSTEP_LONG_PAUSE;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
    }
    // The end: who has won, the total of the pair, or the player's total and the medal of the World Tour.
    CStageBase *session = g_session;
    if (m_splitScreen) {
        if (session->mode->IsCrashBattle()) {
            QueueTwoPlayerRows(scoreStolen);
        } else {
            m_kind[m_count] = TALLYSTEP_COMBINED_TOTAL;
            m_arg[m_count] = 0;
            m_value[m_count] = 0;
            m_count++;
        }
    } else {
        m_kind[m_count] = TALLYSTEP_TOTAL;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        if ((void *)session->owner == (void *)&g_game.series)
            QueueMedalRow();
    }
    m_kind[m_count] = TALLYSTEP_LONG_PAUSE;
    m_arg[m_count] = 0;
    m_value[m_count] = 0;
    m_count++;
}

// FUNCTION: 0x000732e0 ?QueueCashBonusRows@CB3CrashAftermathPage@@QAEXXZ
// Queues the rows of the cash bonuses: one with the icon per bonus of the player who has most of them, then as
// many that count its points. Their arguments are each player's kinds of bonus (player 0 in
// the arg column, player 1 in the value column).
void CB3CrashAftermathPage::QueueCashBonusRows()
{
    int numPlayers = (m_splitScreen != 0) + 1;
    unsigned char headerStart = m_count;
    unsigned char maxAwards = 0;
    for (int player = 0; player < numPlayers; player++) {
        unsigned char awardCount = g_crashScore.m_numCashBonuses[g_raceState.racerPool[player].progress.slot];
        if (awardCount > maxAwards) {
            maxAwards = awardCount;
        }
    }
    unsigned char detailStart = headerStart + maxAwards;
    for (int row = 0; row < maxAwards; row++) {
        m_kind[m_count] = TALLYSTEP_ADD_ICONS;
        m_count++;
    }
    for (int row = 0; row < maxAwards; row++) {
        if (m_splitScreen) {
            m_kind[m_count] = TALLYSTEP_COUNT_BOTH;
        } else {
            m_kind[m_count] = TALLYSTEP_COUNT_ONE;
        }
        m_count++;
    }
    // Each player's bonuses, in both sets of rows. The first of 5000 is the crashbreaker's if the player has used it.
    for (int player = 0; player < numPlayers; player++) {
        CRacer *racer = &g_raceState.racerPool[player];
        int slot = racer->progress.slot;
        int column = player * ROWS;     // into m_arg; the second player's is m_value, the array behind it
        bool shownBonus = false;
        for (int award = 0; award < maxAwards; award++) {
            switch (g_crashScore.m_cashBonuses[slot][award]) {
            case TALLYAWARD_5000 :
                if (!shownBonus && g_crashScore.m_breakerUsed[slot]) {
                    m_arg[column + detailStart + award] = m_arg[column + headerStart + award] = TALLYAWARD_CRASHBREAKER;
                    shownBonus = true;
                } else {
                    m_arg[column + detailStart + award] = m_arg[column + headerStart + award] = TALLYAWARD_5000;
                }
                break;
            case TALLYAWARD_10000 :
                m_arg[column + detailStart + award] = m_arg[column + headerStart + award] = TALLYAWARD_10000;
                break;
            case TALLYAWARD_20000 :
                m_arg[column + headerStart + award] = TALLYAWARD_20000;
                m_arg[column + detailStart + award] = TALLYAWARD_20000;
                break;
            default :
                m_arg[column + headerStart + award] = TALLYAWARD_NONE;
                m_arg[column + detailStart + award] = TALLYAWARD_NONE;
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
static __forceinline void SetRowArg(CB3CrashAftermathPage *s, int player, unsigned char entry, int start, int award)
{
    s->m_arg[entry + start + player * CB3CrashAftermathPage::ROWS] = award;     // the second player's: m_value
}

static __forceinline void SetRow(CB3CrashAftermathPage *s, unsigned char entry, int start, int kind, int arg)
{
    s->m_kind[entry + start] = kind;
    s->m_arg[entry + start] = arg;
}

static __forceinline void SetRowAll(CB3CrashAftermathPage *s, unsigned char entry, int start, int kind, int arg, int value)
{
    s->m_kind[entry + start] = kind;
    s->m_arg[entry + start] = arg;
    s->m_value[entry + start] = value;
}

// FUNCTION: 0x00073490 ?QueueMultiplierRows@CB3CrashAftermathPage@@QAEX_N@Z
// Queues a row for each crash pickup a player collected (twice, four times, half), then the rows of
// the multiplier that comes out of them. With `scoreStolen` (a score stealer was picked up) the two
// players change places.
// GAME BUG (0x73490, kept for matching): the two players share the kinds of the rows, but each places the pause before its
// heartbreaker by its own count. With a "x2" for one player and a heartbreaker for the other the pause takes the row of the
// "x2", whose big icon is not shown. The amounts are right.
// The equal SetRowArg calls in both arms of the split-screen test must stay.
void CB3CrashAftermathPage::QueueMultiplierRows(bool scoreStolen)
{
    int players, rowKind;
    if (m_splitScreen) {
        players = 2;
        rowKind = TALLYSTEP_ICON_PAIR;
    } else {
        players = 1;
        rowKind = TALLYSTEP_ICON;
    }
    // As many rows as the player with the most multipliers has.
    unsigned char start = m_count;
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
        m_kind[j + start] = rowKind;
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
            if (m_splitScreen) {
                m_kind[entry + start] = TALLYSTEP_ICON_PAIR;
                SetRowArg(this, i, entry++, start, TALLYAWARD_HEARTBREAKER);
            } else {
                m_kind[entry + start] = TALLYSTEP_ICON;
                SetRowArg(this, i, entry++, start, TALLYAWARD_HEARTBREAKER);
            }
            SetRowAll(this, entry, start, TALLYSTEP_HEARTBREAKER, 0, 0);
            anyHeartbreaker = true;
        }
    }
    m_count = m_count + most;
    if (anyHeartbreaker)
        m_count = m_count + 2;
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
    if (m_splitScreen)
        secondPickups = (&g_localCrashPickups)[secondPlayer * 0x27e0];
    else
        secondPickups = 0;
    bool cooperative = g_crashScore.m_cooperative;
    int firstAward =RowArg(PickRow(firstPickups, secondPickups, cooperative));
    int secondAward;
    if (!m_splitScreen) {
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
    if (m_splitScreen && mode->IsCooperative()) {
        m_kind[m_count] = TALLYSTEP_PAIR_MEETS;
        if (firstAward == 0 && secondAward == 0) {
            unsigned char pickups1 = (&g_localCrashPickups)[0];
            m_arg[m_count] = (pickups1 & CRASHPICKUP_HALF) ? TALLYAWARD_HEARTBREAKER : (pickups1 & CRASHPICKUP_FOUR_TIMES) ? TALLYAWARD_FOUR_TIMES : (pickups1 & CRASHPICKUP_DOUBLE) ? TALLYAWARD_DOUBLE : TALLYAWARD_NONE;
            int value;
            if (!m_splitScreen) {
                value = 0;
            } else {
                unsigned char pickups2 = (&g_localCrashPickups)[0x27e0];
                value = (pickups2 & CRASHPICKUP_HALF) ? TALLYAWARD_HEARTBREAKER : (pickups2 & CRASHPICKUP_FOUR_TIMES) ? TALLYAWARD_FOUR_TIMES : (pickups2 & CRASHPICKUP_DOUBLE) ? TALLYAWARD_DOUBLE : TALLYAWARD_NONE;
            }
            m_value[m_count] = value;
        } else {
            m_arg[m_count] = firstAward;
            m_value[m_count] = secondAward;
        }
        m_count++;
        m_kind[m_count] = TALLYSTEP_PAIR_RESULT;
        m_arg[m_count] = firstAward;
        m_value[m_count] = secondAward;
        m_count++;
    }
    // The multiplied amount goes into the money bars.
    if (firstAward != 0 || secondAward != 0) {
        m_kind[m_count] = TALLYSTEP_ADD_ICONS;
        m_arg[m_count] = firstAward;
        m_value[m_count] = secondAward;
        m_count++;
        m_kind[m_count] = TALLYSTEP_PAY_MULTIPLIED;
        m_arg[m_count] = firstAward;
        m_value[m_count] = secondAward;
        m_count++;
    }
}

// FUNCTION: 0x00073950
// Queues the row with the medal of a world tour event; none without a medal.
void CB3CrashAftermathPage::QueueMedalRow()
{
    switch (g_raceState.racerPool[0].progress.finalScore.crashMedal) {
    case MEDAL_BRONZE:
        m_kind[m_count] = TALLYSTEP_MEDAL;
        m_arg[m_count] = TALLYAWARD_BRONZE;
        break;
    case MEDAL_SILVER:
        m_kind[m_count] = TALLYSTEP_MEDAL;
        m_arg[m_count] = TALLYAWARD_SILVER;
        break;
    case MEDAL_GOLD:
        m_kind[m_count] = TALLYSTEP_MEDAL;
        m_arg[m_count] = TALLYAWARD_GOLD;
        break;
    case MEDAL_NONE:
        return;
    }
    m_value[m_count] = 0;
    m_count++;
}

// FUNCTION: 0x000739f0
// Queues the closing rows of a two-player event: the three of a stolen score, then the one that says which of the two earned
// more, or that they are level. Each of the three arms must store Arg and Value itself.
void CB3CrashAftermathPage::QueueTwoPlayerRows(bool scoreStolen)
{
    if (scoreStolen) {
        m_kind[m_count] = TALLYSTEP_STEALER;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        m_kind[m_count] = TALLYSTEP_STEALER_DROPS;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
        m_kind[m_count] = TALLYSTEP_SWAP_SCORES;
        m_arg[m_count] = 0;
        m_value[m_count] = 0;
        m_count++;
    }
    int mine = g_localCrashScore;
    int other = g_secondCrashScore;
    m_kind[m_count] = TALLYSTEP_WINNER;
    if (mine == other) {
        m_arg[m_count] = TALLYAWARD_DRAW;
        m_value[m_count] = TALLYAWARD_DRAW;
    } else if (mine > other) {
        m_arg[m_count] = TALLYAWARD_PLAYER1_WINS;
        m_value[m_count] = TALLYAWARD_PLAYER1_WINS;
    } else {
        m_arg[m_count] = TALLYAWARD_PLAYER2_WINS;
        m_value[m_count] = TALLYAWARD_PLAYER2_WINS;
    }
    m_count++;
}
