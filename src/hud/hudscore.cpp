// The score widget of the race HUD (CB3HUDScore): the counter with its bar at the top, and the message line below it (gap to the
// rivals, ranks reached, distance to go, boost prompts).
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
#include "core/inobject.h"
#include <stdio.h>
#include "core/rdataconst.h"
#include "cg1/wstring.h"
#include "score/crashmessage.h"
#include "hud/hudscore.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupTextBox
#include "core/conv.h"
#include <float.h>
#include "core/maths.h"                 // MinF
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/musicplayerdata.h"      // g_language
#include "world/entitymgr.h"            // g_frameTime
#include "game/b3game.h"
#include "game/racers.h"
#include "game/eventrequest.h"          // g_splitScreenStage
#include "gamemodes/gamemode.h"
#include "net/netsession.h"
#include "score/combo.h"
#include "frontend/femode.h"            // g_onlineStage
#include "render/graphicsmgr.h"
#include <xmmintrin.h>
#include "hud/awardmessage.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "hud/timerwidget.h"
#include "hud/takedownswidget.h"
#include "frontend/flow.h"              // LANGUAGE_

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or
// move them alone.
const float krCounterBarX           = 0.0f;
const float krCounterTextInset      = 7.0f;
const float krCounterBarHeight       = 110.0f;
const float krCounterBarOffsetX     = 36.0f;
const float krCounterTextWidth      = 80.0f;
const float krBarMessageHeight   = 28.0f;
const float krMessageFadeInTime  = 0.07f;
const float krMessageFlashTime   = 0.1f;
const float krMessageGrowLength  = 0.2f;
const float krMessageHoldTime    = 1.0f;
const float krMessageShrinkTime  = 0.3f;
const float krMessageFadeOutTime = 0.1f;
const float krMessageEndDelay    = 0.0f;
const float krInfoLineLeaveTime   = 0.2f;
const float krInfoLineStepBackTime    = 0.1f;
const float krInfoLineStayTime      = 4.5f;
const float krInfoLineEnterTime  = 0.2f;
const float krInfoLineEndDelay      = 0.0f;
const float krCounterStartDelay     = 0.0f;
const float krCounterLeaveTime     = 0.1f;
const float krCounterEnterTime    = 0.1f;
const float krCounterEndDelay       = 0.0f;
const float krCounterBarWidth       = 190.0f;
const float krGapMessageTime     = 5.0f;
const float krLongMessageTime    = 30.0f;
const float krTakedownMessageDelay    = 4.0f;
const float krLastTakedownDelay       = 4.0f;
const int kRankText[3] = { TEXT_ONE_MORE_TO_BRONZE, TEXT_ONE_MORE_TO_SILVER, TEXT_ONE_MORE_TO_GOLD };
const int kRankGainText[3] = { TEXT_BRONZE_AT_TAKEDOWNS, TEXT_SILVER_AT_TAKEDOWNS, TEXT_GOLD_AT_TAKEDOWNS };
const float krGapBehindLimit     = -300.0f;
const float krGapAheadLimit      = 500.0f;
const float krNoGapMessage       = -5.0f;

const float krBarBoxRim = krCounterTextInset * 3.0f;                       // 0x0054FBC4 21
const float krCounterTop = krHudTextTop;                                // 0x0054FC38 36
const float krCounterTextTime = krMessageShrinkTime;                       // 0x0054FBE4 0.3
const float krMessageOpenAt = krMessageFadeInTime;                      // 0x0054FBC0 0.07
const float krMessageFlashed = krMessageOpenAt + krMessageFlashTime;    // 0x0054FBC8 0.17
const float krMessageBig = krMessageFlashed + krMessageGrowLength;      // 0x0054FBF8 0.37
// The zero vectors here and in front of krCounterStayFrom stand for objects of the original that left only a gap in the compiler's
// numbering. How many there were, and their names, are guesses.
const CVec2 kMessagePosA(0.0f, 0.0f), kMessagePosB(0.0f, 0.0f), kMessagePosC(0.0f, 0.0f), kMessagePosD(0.0f, 0.0f), kMessagePosE(0.0f, 0.0f), kMessagePosF(0.0f, 0.0f);
const CVec2 kMessageSizeA(0.0f, 0.0f), kMessageSizeB(0.0f, 0.0f), kMessageSizeC(0.0f, 0.0f), kMessageSizeD(0.0f, 0.0f), kMessageSizeE(0.0f, 0.0f), kMessageSizeF(0.0f, 0.0f);
const float krMessageStayMoment = krMessageBig + krMessageHoldTime;     // 0x0054FBF0 1.37
const float krMessageShrinkEnd = krMessageStayMoment + krMessageShrinkTime; // 0x0054FC3C 1.67
const float krMessageDim = krMessageShrinkEnd + krMessageFadeOutTime;   // 0x0054FC24 1.77
const float krMessageFinish = krMessageDim;                             // 0x0054FBD4 1.77
// These are compared with the time left (CBarGauge::slide), so the first of them belong to the way out, not to the way in.
const float krInfoLineLeaveFrom = krInfoLineLeaveTime;                  // 0x0054FC10 0.2
const float krInfoLineStepBackFrom = krInfoLineLeaveFrom + krInfoLineStepBackTime; // 0x0054FC20 0.3
const float krInfoLineStayFrom = krInfoLineStepBackFrom + krInfoLineStayTime;      // 0x0054FBD0 4.8
const float krInfoLineEnterFrom = krInfoLineStayFrom + krInfoLineEnterTime;             // 0x0054FBA0 5
const float krInfoLineTotalTime = krInfoLineEnterFrom;                                  // 0x0054FBEC 5
const float krInfoLineStartX = krScreenWidth;                             // 0x0054FC34 640
const float krInfoLineMiddleX = krScreenWidth * 0.5f;                        // 0x0054FBD8 320
const float krInfoLineEnterWay = krInfoLineStartX - krInfoLineMiddleX;            // 0x0054FC50 320
const float krInfoLineBackX = krInfoLineMiddleX + krFifty;                      // 0x0054FBB0 370
const float krInfoLineRestX = krInfoLineMiddleX;                                // 0x0054FBCC 320
const float krInfoLineBackWay = krInfoLineBackX - krInfoLineRestX; // 0x0054FC28 50
const float krInfoLineLeaveX = krInfoLineBackX;                               // 0x0054FBBC 370
const float krInfoLineLeaveWay = 0.0f - krInfoLineLeaveX;                    // 0x0054FC08 -370
const float krInfoLineLabelRoom = 128.0f - (krBarBoxRim + 15.0f);          // 0x0054FBF4 92
const float krBarInnerTop = 94.0f - (krBarBoxRim + 15.0f);              // 0x0054FBDC 58
const float krCounterStayTime = krMessageFinish + 2.0f;                       // 0x0054FC44 3.77
const float krCounterLeaveFrom = krCounterLeaveTime;                       // 0x0054FC0C 0.1
const CVec2 kSlotPosA(0.0f, 0.0f), kSlotPosB(0.0f, 0.0f), kSlotPosC(0.0f, 0.0f), kSlotPosD(0.0f, 0.0f), kSlotPosE(0.0f, 0.0f), kSlotPosF(0.0f, 0.0f);
const float krCounterStayFrom = krCounterLeaveFrom + krCounterStayTime;          // 0x0054FC30 3.87 (the order of the terms must stay)
const float krCounterTotalTime = krCounterStayFrom + krCounterEnterTime;        // 0x0054FC04 3.97
const float krCounterStartTime = krCounterTotalTime;                             // 0x0054FC14 3.97
const float krBarFitWidth = krScreenRight - 30.0f;                      // 0x0054FBB8 580

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants113(float r) { return r * krCounterBarX + r * krCounterBarHeight + r * krCounterBarOffsetX + r * krCounterTextWidth + r * krMessageEndDelay + r * krInfoLineEndDelay + r * krCounterStartDelay + r * krCounterEndDelay + r * krGapMessageTime + r * krLongMessageTime + r * krGapBehindLimit + r * krNoGapMessage; }

// CGt2dFrame::AddChild (0x1C1530) in the form in which the game expands it in Prepare: a new child frame of `parent`.
static __forceinline CGt2dFrame *StrikeAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (!block)
        block = 0;                              // must stay: the game sets it to 0 again
    else {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // parent, pos and size must be stored before `block++`, the colour behind it
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// An (id, pool) pair of the score widget (+0xC0 / +0xC4 and +0x138 / +0x13C).
struct CBarSlotRef
{
    int   id;
    short pool;
};

// FUNCTION: 0x00056db0 ?Prepare@CB3HUDScore@@QAE_NHHHH@Z
// Sets the widget up for one player's HUD: scale for split screen, the player's race progress, the parts that `mask` leaves on
// (0x10 clears m_on, 1 / 2 / 4 / 8 switch m_13f .. m_142 on; the final-lap message needs a race with laps), and empty values.
bool CB3HUDScore::Prepare(int anchor, int flags, int player, int mask)
{
    CB3HUDComponent::Init(2, player, 4, 2, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_playerIdx = player;
    CRacer *racer = &g_raceState.racerPool[player];
    m_racer = racer;
    m_progress = &m_racer->progress;
    m_on = (mask & 0x10) != 0x10;
    m_13f = (mask & 1) == 1;
    m_showFinalLap = (mask & 2) == 2;
    m_showGaps = (mask & 4) == 4;
    m_142 = (mask & 8) == 8;
    m_bonus = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CChallenge *>(&g_game.series) && g_game.series.event)
        m_bonus = IsBeginnerEvent(g_game.series.event->id);
    int laps = g_game.current->GetNumLaps();   // must be called before the test of pointToPoint
    if (g_raceState.pointToPoint || laps <= 1)
        m_showFinalLap = false;
    m_scoreTimeLeft = -1.0f;
    m_shownTakedowns = 0;
    m_lastSplit = 0;
    m_shownPoints = 0;
    m_targetPoints = 0;
    m_lastTakedownDelay = 0.0f;
    m_messageShown[0] = false;
    m_messageShown[1] = false;
    m_messageShown[2] = false;
    m_messageShown[3] = false;
    m_messageShown[4] = false;
    m_boostPromptDelay = 5.0f;
    m_scoreLabel = 0;
    m_scoreText = 0;
    m_scoreBar = 0;
    m_heldTotal = 0;
    m_heldPoints[0] = 0;
    m_heldPoints[1] = 0;
    m_messageText = 0;
    CBarSlotRef none;                   // ONLY-MATCHING: m_138 / m_13c are copied from this cleared pair
    memset(&none, 0, sizeof(none));
    CHudSprite **root = &m_root;        // ONLY-MATCHING: through a pointer, so that it is loaded after the stores above
    CGt2dFrame *n = StrikeAddChild((CGt2dFrame *)*root);
    m_node = n;
    CGt2dFrame *r = m_node;
    r->pos.x = 0.0f;        // the game's own reset of the new node's rectangle
    r->pos.y = 0.0f;
    CVec2 *rs = &r->size;   // must stay a pointer
    rs->x = 1.0f;
    rs->y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    m_messageUntil = 0.0f;
    short *poolId = &m_poolId;
    short pool = *poolId;               // must be read before the first pair is written
    int *c0 = &m_c0;                    // ONLY-MATCHING: the four stores go through pointers, for their order
    *c0 = 0;
    short *c4 = &m_messagePool;
    *c4 = pool;
    int *p138 = &m_138;
    short *p13c = &m_13c;
    *p138 = none.id;
    *p13c = none.pool;
    // ONLY-MATCHING: both arms are the same and the compare gives no instruction; it keeps `r` and `pool` in use up to here.
    if ((short)(int)r == pool)
        m_nextDistance = -5.0f;
    else
        m_nextDistance = -5.0f;
    m_racersLeft = 0;
    m_finishCountdown = kTwenty;
    return true;
}

// A short string buffer: the inline text and an optional heap pointer that replaces it.
struct SShortText
{
    UTF16  text[30];
    UTF16 *heap;
};

// ---- UpdateSmallMessage 0x57040 helpers --------------------------------------------------------------------
#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60 compared with the takedowns (0x24400)
#define g_singleRaceLogic IN_OBJECT(g_game, 0x2d9a0, CB3StageLogic *)  // 0x004D4B40
#define g_roadRageLogic IN_OBJECT(g_game, 0x2da88, CB3StageLogic *)  // 0x004D4C28
#define g_roadRage2PLogic IN_OBJECT(g_game, 0x2dd00, CB3StageLogic *)  // 0x004D4EA0

// The text ids of the three rank messages are in kRankText (0x38983C) and kRankGainText (0x389848) at the top.

// Time at gate `i` counted from the start of the race (the last 8 are kept), -1 if it is not one of them.
static __forceinline float RingAt(CRaceProgress *p, int i)
{
    if (i < 0)
        return -1.0f;
    int end = (p->numGates + 1) * p->lap + p->numGatesPassed;
    if (end - i >= 8 || end <= i)
        return -1.0f;
    return *(float *)&p->gateTimes[i % 8];
}

static __forceinline const UTF16 *BarText(int index) { return g_textBank->strings[index]; }

// The gates a racer has passed: (gates per lap) * lap + the gates of this lap.
static __forceinline int BarSplit(CRaceProgress *p)
{
    int n = p->numGates + 1;
    n *= p->lap;
    return n + p->numGatesPassed;
}

// True while a message that started at `start` is due: after the entry's last one and not yet too old.
static __forceinline bool BarWindow(CB3HUDScore *widget, CBarEntry *entry, float start)
{
    if (start > entry->endTime && start + krInfoLineTotalTime > widget->m_progress->time)
        return true;
    return false;
}

// A distance in miles, or in kilometres where the language uses them.
static __forceinline float BarUnits(float d)
{
    if (g_language == LANGUAGE_ENGLISH_UK || g_language == LANGUAGE_ENGLISH)
        d *= 0.0006213712f;
    else
        d *= 0.001f;
    return d;
}

// CRaceProgress::LapDistance (0x194380) expanded. Its last line is never reached at the caller, but must stay.
static __forceinline float SplitPos(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    float start = 0.0f;
    if (p->split)
        start = g_raceState.splits[p->split - 1].distance;
    float seg = g_raceState.splits[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
}
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);

// FUNCTION: 0x00057040 ?UpdateSmallMessage@@YGXPAVCB3HUDScore@@M@Z
// Per-frame step of the message line under the race HUD. First it finds out which messages are due: the gap to the next rival at
// a gate (gapMsg), how many takedowns the next medal or the win needs (takedownsMsg), heavy damage (heavyDamage), how to
// boost (bonusMsg), in online road rage where the blue team is (behindMsg: all behind, escapingMsg: all escaping, distMsg: miles to go,
// lastMsg: one left), and online lost players and the way out to the lobby. The first due one is shown: the
// network's before all others, then the damage, the final lap, and the rest in the order given here; then its sound plays.
// Must stay: `#pragma inline_depth(0)` around Post and Max only (the game calls these two), RaceLength in both arms of each
// point-to-point test, and `entry` declared before `hold`.
void __stdcall UpdateSmallMessage(CB3HUDScore *widget, float dt)
{
    UTF16 buf[64];
    const UTF16 *unitText;
    int   type = AWARDKIND_GOOD_NEWS;
    const UTF16 *shown = 0;
    CBarEntry *entry = (CBarEntry *)&widget->m_messageText;
    bool  hold = false;                 // the two network messages stay as long as they are due

    if (widget->m_progress->time < 0.01f)
        return;

    const UTF16 *bonusText;             // set together with bonusMsg
    // in the order the game clears them, which is the order of the message chain below
    bool  gapMsg = false;
    bool  takedownsMsg = false;
    bool  heavyDamage = false;
    bool  bonusMsg = false;
    bool  behindMsg = false;
    bool  escapingMsg = false;
    bool  distMsg = false;
    bool  lastMsg = false;
    bool  othersGone = false;
    bool  countdown = false;

    bool twoRacer = g_game.current && g_game.current->mode == &g_singleRaceLogic && g_raceState.numRacers == 2;
    bool  show = true;

    // The first time: from which distance on the blue team's miles to go are told, 5 at most.
    if (widget->m_nextDistance == -5.0f) {
        float best = FLT_MAX;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *r = g_raceState.racers[i];
            if (!r->progress.isPursuer) {
                CRaceProgress *rp = &r->progress;
                float left;
                if (g_raceState.pointToPoint) {
                    left = RaceLength(rp->numLaps);
                    left -= rp->LapDistance();
                    left -= rp->distanceOffset;
                } else {
                    left = RaceLength(rp->numLaps);
                    left -= rp->LapProgress();
                }
                left = BarUnits(left);
                if (left < best)
                    best = left;
            }
        }
        float v = (float)(int)best;
        widget->m_nextDistance = v;
        widget->m_nextDistance = MinF(v, 5.0f);
    }

    // At a new gate: the seconds behind the car in front, or for the leader those ahead of the next.
    CRaceProgress *prog = widget->m_progress;
    if (prog->lap >= 0) {
        int idx = BarSplit(prog);
        if (widget->m_lastSplit < idx) {
            int   last = idx - 1;
            CRaceProgress *me = widget->m_progress;
            float mine = RingAt(me, last);
            if (prog->rank > 1) {
                float ahead = -1.0f;
                {
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *r = g_raceState.racers[i];
                        if (prog != &r->progress) {
                            float t = RingAt(&r->progress, last);
                            if (ahead < t)
                                ahead = t;
                        }
                    }
                    if (0.0f < ahead && ahead <= mine) {
                        float diff = mine - ahead;
                        if (diff >= 2.0f) {
                            int whole = (int)diff;
                            FormatInt(&whole, buf, BarText(TEXT_SECONDS_BEHIND));
                            gapMsg = true;
                            if (twoRacer && whole > 3) {
#pragma inline_depth(0)
                                widget->m_progress->combo.Post(AWARD_HE_IS_LOSING_YOU, 0, -1, false);
#pragma inline_depth()
                            }
                        } else if (diff >= 1.0f) {
                            WStrNCpy(buf, BarText(TEXT_A_SECOND_BEHIND), 0x40);
                            gapMsg = true;
                        }
                    }
                }
                widget->m_lastSplit = idx;
            } else {
                float behind = FLT_MAX;
                {
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *r = g_raceState.racers[i];
                        if (prog != &r->progress) {
                            float t = RingAt(&r->progress, last);
                            if (0.0f < t && t < behind)
                                behind = t;
                        }
                    }
                    if (behind < FLT_MAX) {
                        if (mine < behind) {
                            float diff = behind - mine;
                            if (diff >= 2.0f) {
                                int whole = (int)diff;
                                FormatInt(&whole, buf, BarText(TEXT_SECONDS_AHEAD));
                                gapMsg = true;
                                if (twoRacer && whole <= 5 && 0.0f < widget->m_progress->LapFraction()) {
#pragma inline_depth(0)
                                    widget->m_progress->combo.Post(AWARD_ON_YOUR_TAIL, 0, -1, false);
#pragma inline_depth()
                                }
                            } else {
                                if (diff >= 1.0f) {
                                    WStrNCpy(buf, BarText(TEXT_A_SECOND_AHEAD), 0x40);
                                    gapMsg = true;
                                }
                                if (twoRacer) {
#pragma inline_depth(0)
                                    widget->m_progress->combo.Post(AWARD_ON_YOUR_TAIL, 0, -1, false);
#pragma inline_depth()
                                }
                            }
                        }
                        widget->m_lastSplit = idx;
                    }
                }
            }
        }
    }

    // A takedown more: how many are needed for the next medal, with a text of its own when only one is missing.
    prog = widget->m_progress;
    if (prog->takedownTargets != 0 && prog->takedowns != widget->m_shownTakedowns &&
        prog->takedownTime + krTakedownMessageDelay < prog->time) {
        int cur = prog->takedowns;
        widget->m_shownTakedowns = cur;
        int k = prog->takedownMedal;
        if (k == MEDAL_NONE)
            k = MEDAL_BRONZE;
        else if (k == MEDAL_GOLD || ++k == MEDAL_NONE)
            goto afterRank;
        {
            if (cur == prog->takedownTargets[k] - 1)
                WStrNCpy(buf, BarText(kRankText[k]), 0x40);
            else
                FormatInt(&prog->takedownTargets[k], buf, BarText(kRankGainText[k]));
            type = AWARDKIND_GOLD_MEDAL;
            takedownsMsg = true;
        }
    }
afterRank:

    // The car has less than a tenth of its health left: say so once.
    if (!g_game.current || g_game.current != (CStageBase *)&g_game.splitScreenStage ||
        g_game.current->mode == &g_roadRage2PLogic) {
        bool low = widget->m_progress->carHealth < 0.1f;
        if (low != widget->m_messageShown[3]) {
            if (low)
                heavyDamage = true;
            else
                widget->m_messageShown[3] = false;
        }
    }

    // Split-screen Road Rage: one takedown short of the win.
    if (g_game.current->mode == &g_roadRage2PLogic && widget->m_progress->takedowns == g_takedownTarget - 1) {
        if (widget->m_lastTakedownDelay == 0.0f)
            widget->m_lastTakedownDelay = krLastTakedownDelay;
        else {
            widget->m_lastTakedownDelay -= g_frameTime;
            if (widget->m_lastTakedownDelay <= 0.0f) {
                takedownsMsg = true;
                WStrNCpy(buf, BarText(TEXT_ONE_MORE_TAKEDOWN_TO_WIN), 0x40);
                widget->m_lastTakedownDelay = -1.0f;
            }
        }
    }

    // In an event for beginners (IsBeginnerEvent; not a bonus event, as the name m_bonus says): the boost bar has
    // been ready for five seconds and the player has not boosted: tell which button does it.
    if (widget->m_bonus && !widget->m_messageShown[4]) {
        if (widget->m_progress->boostBar.m_fill >= widget->m_progress->boostBar.m_minFill && !widget->m_progress->boostBar.m_boosting) {
            widget->m_boostPromptDelay -= g_frameTime;
            if (widget->m_boostPromptDelay <= 0.0f) {
                bonusText = BarText(TEXT_HOLD_A_TO_BOOST);
                widget->m_boostPromptDelay = krPromptMargin;
                bonusMsg = true;
                widget->m_messageShown[4] = true;
            }
        } else
            widget->m_boostPromptDelay = 5.0f;
    }

    // Online Road Rage: for the red team where the blue cars are; for both how far these have to go and how many are left.
    if (g_game.current->mode->GetOnlineGameModeType() == ONLINETYPE_ROAD_RAGE) {
        CRaceProgress *local = &g_raceState.racerPool[0].progress;
        bool allBehind = true;
        bool allEscaping = true;
        int n = 0;
        if (!local->isPursuer) {
            allBehind = false;
            allEscaping = false;
        }
        for (int i = 0; i < g_raceState.numRacers; i++) {
            // ONLY-MATCHING: both arrays are reached from one element pointer
            CRacer *const *racer = &g_raceState.racers[i];
            const float *gap = (const float *)((char *)racer + (0x18F0 - 0x24));     // each racer's distance to the local player
            CRacer *r = *racer;
            if (!r->progress.isPursuer && krGapBehindLimit < *gap)       // 0x00389854
                allBehind = false;
            if (!r->progress.isPursuer && *gap < krGapAheadLimit)
                allEscaping = false;
            {
                if (!r->progress.isPursuer && !r->progress.retired && (r->progress.kind != RACERKIND_NETWORK || !((CNetPlayer *)r->progress.netPlayer)->m_dropped)) {
                    CRaceProgress *rp = &r->progress;
                    float d;
                    if (g_raceState.pointToPoint) {
                        d = RaceLength(rp->numLaps);
                        d -= SplitPos(rp);
                        d -= rp->distanceOffset;
                    } else {
                        d = RaceLength(rp->numLaps);
                        d -= rp->LapProgress();
                    }
                    if (g_language == LANGUAGE_ENGLISH_UK || g_language == LANGUAGE_ENGLISH) {
                        d *= 0.0006213712f;
                        unitText = BarText(TEXT_TO_GO_MILES);
                    } else {
                        d *= 0.001f;
                        unitText = BarText(TEXT_TO_GO_KM);
                    }
                    if (0.0f < widget->m_nextDistance && d < widget->m_nextDistance) {
                        int shownDist = (int)widget->m_nextDistance;
                        distMsg = true;
                        if (shownDist == 1)     // singular and plural share one text in the game (its dead `cmp eax,1`)
                            FormatIntUnit(&shownDist, buf, BarText(TEXT_BLUE_TEAM_HAVE_TO_GO), &unitText);
                        else
                            FormatIntUnit(&shownDist, buf, BarText(TEXT_BLUE_TEAM_HAVE_TO_GO), &unitText);
                        widget->m_nextDistance -= 1.0f;
                    }
                }
            }
            if (!r->progress.isPursuer && !r->progress.retired &&
                (r->progress.kind != RACERKIND_NETWORK || !((CNetPlayer *)r->progress.netPlayer)->m_dropped) &&
                r->progress.finalScore.finishReason == FINISH_NONE)
                n++;
        }
        if (allBehind)
            behindMsg = true;
        if (allEscaping)
            escapingMsg = true;
        if (widget->m_racersLeft != 1 && n == 1)
            lastMsg = true;
        widget->m_racersLeft = n;
    }

    // Online: has every other player gone, and is the way back to the lobby being counted down?
    if (g_onlineStage) {
        othersGone = true;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i] && !g_netSession.m_players[i]->m_dropped) {
                othersGone = false;
                break;
            }
        }
        if (((CB3OnlineStageLogic *)g_game.current->mode)->m_statusArrived) {
            countdown = true;
            widget->m_finishCountdown -= dt;
        } else {
            countdown = false;          // the game clears it again too (0x57AC9)
            widget->m_finishCountdown = 20.0f;
        }
    }
    int lapsLeft = g_game.current->GetNumLaps();

    // Choose the message: the first that is due.
    if (othersGone) {
        shown = BarText(TEXT_LOST_CONNECTION);
        type = AWARDKIND_TEXT_BOX;
        hold = true;
        show = false;
    } else if (countdown) {
        SShortText arg;
        char num[32];
#pragma inline_depth(0)
        int secs = Max((int)(widget->m_finishCountdown + 0.9f), 0);
#pragma inline_depth()
        const UTF16 *fmt = BarText(TEXT_EXITING_TO_LOBBY_IN);
        arg.heap = 0;
        sprintf(num, "%d", secs);
        Utf8ToUnicode(num, arg.text, 30);
        WStrFormat(buf, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
        shown = buf;
        type = AWARDKIND_TEXT_BOX;
        hold = true;
        show = false;
    } else if (heavyDamage && BarWindow(widget, entry, widget->m_progress->time)) {
        widget->m_messageShown[3] = true;
        shown = BarText(TEXT_DAMAGE_CRITICAL);
        type = AWARDKIND_BAD_NEWS;
        g_sfx.Play(g_sfx.m_gameBank, SOUND_SPEEDUP, 1.0f, 1.0f, false, 0.0f);
    } else if (widget->m_showFinalLap && widget->m_progress->lap + 1 == lapsLeft &&
               BarWindow(widget, entry, widget->m_progress->lapStartTime)) {
        shown = BarText(TEXT_FINAL_LAP);
        show = true;
    } else if (widget->m_showGaps && gapMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
        show = true;
    } else if (takedownsMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
    } else if (bonusMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        show = false;
        shown = bonusText;
    } else if (behindMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(TEXT_BLUE_TEAM_BEHIND_YOU);
    } else if (escapingMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(TEXT_BLUE_TEAM_ESCAPING);
    } else if (distMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
    } else if (lastMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(TEXT_ONE_BLUE_TO_CATCH);
    }

    ShowBarEntry(shown, entry, widget, type, dt, hold);
    if (!shown || !show)
        return;

    // Its sound.
    switch (type) {
    case AWARDKIND_BAD_NEWS:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_BAD, 1.0f, 1.0f, false, 0.0f);
        return;
    case AWARDKIND_TARGET:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_TROPHY, 0.9f, 1.0f, false, 0.75f);
        return;
    case AWARDKIND_TAKEDOWN: {
        int diff = 0;
        if (g_game.current && g_game.current->owner == (CChallenge *)&g_game.series && g_game.current->mode == &g_roadRageLogic)
            diff = g_raceState.racerPool[0].progress.takedowns -
                   g_raceState.racerPool[0].progress.takedownTargets[MEDAL_GOLD];
        if (diff > 0) {
            if (diff < 5) {
                g_sfx.PlayTakedownHit(diff);
                return;
            }
            if (diff > 4) {             // always true: the game tests it again (0x57E9C)
                int level = diff - 5;
                if (level > 4)
                    level = 4;
                g_sfx.PlayTakedown(level);
                return;
            }
            break;
        }
        g_sfx.PlayTakedownHit(0);
        return;
    }
    case AWARDKIND_BRONZE_MEDAL:        // the medals must stay three copies
        g_sfx.Play(g_sfx.m_gameBank, SOUND_DING, 1.0f, 1.0f, false, 0.0f);
        break;
    case AWARDKIND_SILVER_MEDAL:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_DING, 1.0f, 1.0f, false, 0.0f);
        break;
    case AWARDKIND_GOLD_MEDAL:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_DING, 1.0f, 1.0f, false, 0.0f);
        break;
    }
    if (type == AWARDKIND_GOOD_NEWS || type == 2 || type == AWARDKIND_ESCAPE || type == AWARDKIND_CRASH_STUNT ||
        type == AWARDKIND_HIT || type == AWARDKIND_CONTACT) {
        g_sfx.Play(g_sfx.m_gameBank, SOUND_SWOOSH, 0.75f, 1.0f, true, 0.0f);
        g_sfx.Play(g_sfx.m_gameBank, SOUND_DING, 0.5f, 1.0f, true, 0.25f);
    }
}

void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);   // 0x0005A920 (hud/timer)
extern UTF16 g_barTitleBuf[];           // 0x00463A50 shared scratch for the formatted prompt title

// ONLY-MATCHING: CFeSpritePool::Alloc 0x1C6850 a second time, with the layer as the first parameter: ShowBarEntry prepares the two
// arguments in the other order than most callers. Both bodies give the same code, which the linker folds into one function.
struct CTexDictNodes : CFeSpritePool
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};

// Moves the first block of the list's heap free list to the front of its used list; 0 if the heap is empty.
static inline CFeBlock *MoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

CFeSpriteDef *CTexDictNodes::AllocNode(int layer, int parent)
{
    CONV_STACK(parent);
    CFeBlock *block = MoveBlock(&m_layers[layer].blocks);
    CHudSprite *spr = (CHudSprite *)(block + 1);
    spr->parent = (CHudSprite *)parent;
    return (CFeSpriteDef *)spr;
}

// The text-box set-up block of AWARDKIND_TEXT_BOX, built once (guard bit 0 of the dword at 0x754C60).
struct SBarBoxParams
{
    float  x, y;                        // +0x00 offset 1.5, 1.5
    float  size, scale;                 // +0x08 30, -5
    CFont *font;                        // +0x10 g_graphicsManager.m_font
    short  a, b;                        // +0x14 0, -1
    // Must be a constructor: the game fills the block at run time.
    __forceinline SBarBoxParams() : x(1.5f), y(1.5f), size(30.0f), scale(-5.0f), font(g_graphicsManager.m_font), a(0), b(-1) {}
};
void PlaceBarGauge(CBarGauge *g, CB3HUDScore *w);

// FUNCTION: 0x00057FA0 ?ShowBarEntry@@YGXPBGPAUCBarEntry@@PAVCB3HUDScore@@HM_N@Z
// Sets up or refreshes one text bar: formats the string into the entry, allocates its text sprite
// from the owner's player view, lays the text out by `type` and then (once the sprite exists)
// places the gauge. With `hold` the bar stands still in the middle (its slide time is set to the end of the stay in every frame);
// otherwise the slide time runs down, and when it has run out the sprite is freed.
void __stdcall ShowBarEntry(const UTF16 *text, CBarEntry *e, CB3HUDScore *owner, int type, float dt, bool hold)
{
    if (text) {
        CFeSpritePool *dict = (CFeSpritePool *)&owner->m_owner->players[owner->m_player].view;
        UTF16 *buf = e->string;
        e->endTime = owner->m_progress->time + krInfoLineTotalTime;
        WStrNCpy(buf, text, 0x40);
        e->slide = krInfoLineTotalTime;
        if (!e->text)
            e->text = (int)((CTexDictNodes *)dict)->AllocNode(e->layer, (int)e->sprite);
        {
            CHudSprite *sp = (CHudSprite *)e->sprite;   // must be loaded once for all eight stores
            sp->pos.x = 0.0f;
            sp->pos.y = 0.0f;
            sp->size.x = 1.0f;
            sp->size.y = 1.0f;
            sp->colour.x = 1.0f;
            sp->colour.y = 1.0f;
            sp->colour.z = 1.0f;
            sp->colour.w = 1.0f;
        }
        switch (type) {
        case AWARDKIND_GOOD_NEWS: {
            CVec4 colour(LerpCall(g_hudManager.yellow, g_hudManager.orange, 0.25f).v);   // must be a copy of the result
            CVec4 colour2(g_hudManager.orange.v);
            CVec2 pos, pivot;
            pivot.x = 0.5f;
            pivot.y = 0.0f;
            pos.x = 0.0f;
            pos.y = 0.0f;
            ((CFeSprite *)e->text)->SetText(&pos, &pivot, &colour, &colour2, krBarMessageHeight, 1.25f, buf, 0x11, krBarFitWidth);
            break;
        }
        case AWARDKIND_BAD_NEWS: {
            CHudSprite *spr = (CHudSprite *)e->text;
            FormatTitleText(g_barTitleBuf, buf, 0x50, false);
            spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.white, PROMPTSTYLE_RED, 2, PROMPTTYPE_STILL, 32.0f, g_barTitleBuf, 0, krBarFitWidth);
            break;
        }
        case AWARDKIND_BRONZE_MEDAL:
        case AWARDKIND_SILVER_MEDAL:
        case AWARDKIND_GOLD_MEDAL: {
            CHudSprite *spr = (CHudSprite *)e->text;
            FormatTitleText(g_barTitleBuf, buf, 0x50, false);
            spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.white, PROMPTSTYLE_GOLD, 2, PROMPTTYPE_STILL, 32.0f, g_barTitleBuf, 0, krBarFitWidth);
            break;
        }
        case AWARDKIND_TEXT_BOX: {
            const UTF16 *a = text;
            int lenText = 0;
            while (a[lenText])
                lenText++;
            int lenBuf = 0;
            if (*buf) {
                const UTF16 *c = buf;
                do {
                    c++;
                    lenBuf++;
                } while (*c);
            }
            if (lenText > lenBuf) {
                // Built on first use (the guard bit is at 0x754C60). pos and pivot must be set after it, in each arm.
                static SBarBoxParams s_box;
                CVec2 pos, pivot;
                pivot.Set(0.5f, 0.0f);
                pos.Set(0.0f, 0.0f);
                ((CFeSpriteDef *)e->text)->SetupTextBox(560.0f, &pos, &pivot, (const struct CFrontEndShared *)&g_hudManager.orange, text,
                                                     &s_box, 3, 2);
            } else {
                CVec2 pos, pivot;
                pivot.y = 0.0f;
                pivot.x = 0.5f;
                pos.Set(0.0f, 0.0f);
                ((CFeSprite *)e->text)->SetText(&pos, &pivot, &g_hudManager.orange, &g_hudManager.orange, 30.0f, 1.25f, buf, 9, krBarFitWidth);
            }
            break;
        }
        }
        e->savedText = *(int *)e->text;
    }
    if (e->text) {
        if (hold) {
            e->slide = krInfoLineStepBackFrom;
            PlaceBarGauge(e, owner);
        } else {
            e->slide = e->slide - dt;
            if (e->slide < 0.0f) {
                CFeSpritePool *dict = (CFeSpritePool *)&owner->m_owner->players[owner->m_player].view;
                dict->Free(e->layer, (void *)e->text);
                e->text = 0;
            } else {
                PlaceBarGauge(e, owner);
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00058380 ?Update@CB3HUDScore@@UAEXM@Z
void CB3HUDScore::Update(float dt)
{
    UpdateSmallMessage(this, dt);
    UpdateScoreObject(dt);
}

// FUNCTION: 0x000583b0
// The place of the message at the time left (`slide` counts down): it comes in from the right to the middle, stays, steps back to
// the right a little and leaves to the left. So the branches stand in the order from its end to its beginning.
void PlaceBarGauge(CBarGauge *g, CB3HUDScore *w)
{
    float x;
    if (g->slide < krInfoLineLeaveFrom) {
        float d = (krInfoLineLeaveFrom - g->slide) * 5.0f;
        x = d * krInfoLineLeaveWay + krInfoLineLeaveX;
    } else if (g->slide < krInfoLineStepBackFrom) {
        float d = (krInfoLineStepBackFrom - g->slide) * kTen;
        x = d * krInfoLineBackWay + krInfoLineRestX;
    } else if (g->slide < krInfoLineStayFrom)
        x = krInfoLineMiddleX;
    else if (g->slide < krInfoLineEnterFrom)
        x = (1.0f - (krInfoLineTotalTime - g->slide) * 5.0f) * krInfoLineEnterWay + krInfoLineMiddleX;
    CVec2 pos;
    pos.x = x - krScreenWidth * 0.5f;
    pos.y = w->m_on ? 55.0f : 0.0f;
    g->sprite->pos = pos;
    CVec2 size;
    size.x = 1.0f;
    size.y = 1.0f;
    g->sprite->size = size;
}

// FUNCTION: 0x000584f0
// Changes one of the two amounts that the counter holds back, and fades the counter in or keeps it on the screen.
void __fastcall SetHeldPoints(int idx, int value, CB3HUDScore *w)
{
    CONV_STACK(w);
    if (w->m_on && w->m_heldPoints[idx] != value) {
        if (w->m_scoreTimeLeft < 0.0f)
            w->m_scoreTimeLeft = krCounterStartTime;
        else if (w->m_scoreTimeLeft < krCounterLeaveFrom) {
            float t = (krCounterLeaveFrom - w->m_scoreTimeLeft) * kTen;
            w->m_scoreTimeLeft = t * kTenth + krCounterStayFrom;
        } else if (w->m_scoreTimeLeft < krCounterStayFrom)
            w->m_scoreTimeLeft = krCounterStayFrom;
        w->m_heldPoints[idx] = value;
        int total = 0;
        w->m_heldTotal = 0;
        for (int i = 0; i < 2; i++) {
            total += w->m_heldPoints[i];
            w->m_heldTotal = total;
        }
    }
}
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);

// FUNCTION: 0x000585b0 ?UpdateScoreObject@CB3HUDScore@@QAEXM@Z
// Per-frame step of the counter: counts the shown number up to the score minus the amounts still held back, fades the counter
// with its time left (m_scoreTimeLeft), and builds its two texts and bar when it appears or frees them when the time is up.
// Must stay: the locals shown, step and target, texU and texV before the ratio, and the blocks around pivot, pos and colours.
void CB3HUDScore::UpdateScoreObject(float dt)
{
    int shown = m_shownPoints;
    m_targetPoints = m_progress->points - m_heldTotal;
    int step = (m_targetPoints - shown) / 20;
    m_shownPoints += Max(step, 1);
    int target = m_targetPoints;
    m_shownPoints = Min(m_shownPoints, target);
    float p = m_scoreTimeLeft - dt;
    m_scoreTimeLeft = p;
    if (p < 0.0f) {
        if (m_scoreLabel) {
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_scoreLabel);
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_scoreText);
            m_scoreLabel = 0;
            m_scoreText = 0;
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_scoreBar);
            m_scoreBar = 0;
        }
        return;
    }
    float a;
    if (krCounterLeaveFrom > p)
        a = 1.0f - (krCounterLeaveFrom - p) * kTen;
    else if (krCounterStayFrom > p)
        a = 1.0f;
    else
        a = (krCounterTotalTime - p) * kTen;
    if (!m_scoreLabel) {
        CHudView *view = &m_owner->players[m_player].view;
        m_scoreLabel = (int)view->AllocSprite(m_poolId + 1, m_root);
        m_scoreText = (int)view->AllocSprite(m_poolId + 1, m_root);
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(krCounterTextInset, krCounterTop - 22.0f);
            ((CHudSprite *)m_scoreLabel)->SetText(&pos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, krHudPanelGap, 1.0f, g_textBank->strings[TEXT_SCORE], 9, FLT_MAX);
        }
        CHudSprite *bar = view->AllocSprite(m_poolId + 1, m_root);
        CVec2 size(krCounterBarWidth, krSafeMarginHeight);     // krCounterBarWidth is at 0x003897A8
        CVec2 anchor(0.0f, krSafeBorderX - 22.0f);
        float inv = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        m_scoreBar = (int)bar;
        float aspect = size.y / size.x;
        float texU = inv * 38.0f;
        float texV = inv * 19.0f;
        bar->u = texU * aspect;
        bar->v = texV * aspect;
        bar->Place(anchor, CVec2(0.5f, 0.5f), size, g_hudManager.white, DrawSplitBar);
    }
    {
        CVec4 c = g_hudManager.lightBlue;
        c.w = a;
        ((CHudSprite *)m_scoreLabel)->colour = c;
    }
    FormatInt(m_scoreDigits, m_shownPoints);
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(14.0f, krCounterTop - 22.0f);
        ((CHudSprite *)m_scoreText)->SetText(&pos, &pivot, &g_hudManager.white, &g_hudManager.yellow, 30.0f, 1.0f, m_scoreDigits, 0x41, FLT_MAX);
    }
    {
        CVec4 c2;
        c2.x = 1.0f;
        c2.y = 1.0f;
        c2.z = 1.0f;
        c2.w = a;
        ((CHudSprite *)m_scoreText)->colour = c2;
    }
}

// FUNCTION: 0x000589e0 ?FormatInt@@YAXPBHPAGPBG@Z
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    SShortText arg;
    char       num[32];
    arg.heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, arg.text, 30);
    WStrFormat(dst, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
}

// FUNCTION: 0x00058a40 ?FormatIntUnit@@YAXPBHPAGPBGPAPBG@Z
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    SShortText t[2];                    // the number, then the unit
    char       num[32];
    t[0].heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, t[0].text, 30);
    t[1].text[0] = 0;
    t[1].heap = (UTF16 *)*unit;
    WStrFormat(dst, fmt, t[0].heap ? t[0].heap : t[0].text, t[1].heap ? t[1].heap : t[1].text, 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
UTF16 g_barTitleBuf[80];                                 // 0x00463A50
// ==== end of data ====
