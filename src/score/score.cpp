// Score / award helpers (config/tu_split.csv tu 495, 0x190220-0x199D60; partial: n2_score).
// The CRaceProgress sub-object (racer+0x10D0) keeps a back pointer to its CRacer at +0xC8.
#include "core/inobject.h"
#include "game/racers.h"
#include "core/rdataconst.h"            // g_k38994C (2.2369363f)
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/netsnapshot.h"
#include "game/locks.h"
#include "app/racetask.h"
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"

// Link-only escape (p572, esc229 linkctx.py kind 2): score's, gamemodes_007's, crashprops' and vehicleaudio's
// harnesses escape g_slotCars. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeSlotCars[] = { g_slotCars };
#include "core/conv.h"
#include "core/valuedb.h"
#include "score/combo.h"
#include "ai/aibehaviour.h"

extern CScoreCombo *ScoreComboReset(CScoreCombo *combo);   // 0x1991F0 (this=EAX, returns it)
extern int g_tailgatePoints[];                              // 0x3F74C0
extern unsigned char g_tailgateMessage[];                   // 0x3A4B0A

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

static inline void *RacerOf(CRaceProgress *p) { return RawAt<void *>(p, 0xC8); }

// FUNCTION: 0x00190270
void NetFlag10_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x10;
}

// FUNCTION: 0x001902a0
void NetFlag10_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x10;
}

// FUNCTION: 0x001902d0
void NetFlag08_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x08;
}

// FUNCTION: 0x00190300
void NetFlag08_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x08;
}

// FUNCTION: 0x001903d0
void NetFlag01_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x01;
}

// FUNCTION: 0x00190400
void NetFlag01_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x01;
}

// ---- 0x190430: registers the score tuning block (3F73A0..3F75D0) with the ValueDB ----
// Mirror of UnregisterScoreTuning (0x192320), below; the externs it uses are declared further down.
// CValueRegistry::Register is the out-of-line call (0x1AEDB0); the rest of RegisterFloat (0x1AEE20) and its
// integer twin is expanded here for every entry. Entry types: VALUE_FLOAT (2) and VALUE_INT (1).
#define SCORE_CFG "../Export/ValueDB/Score.cfg"

static __forceinline void RegisterScoreFloat(void *var, const char *name, const char *group,
                                             float min, float max, unsigned char count, int flags)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, SCORE_CFG, flags);
    e->type = VALUE_FLOAT;
    e->var = var;
    e->count = count;
    e->min = min;
    e->max = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(SCORE_CFG) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

static __forceinline void RegisterScoreInt(void *var, const char *name, const char *group, unsigned char count)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, SCORE_CFG, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = count;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(SCORE_CFG) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

extern float g_score3F73A0, g_score3F73A4, g_oncomingMinSpeed, g_oncomingMinTime, g_oncomingBoostRate;
extern float g_driftMinSpeed, g_driftMinTime, g_driftBoostRate, g_nearTrafficMargin;
extern float g_score3F73C4, g_score3F73C8, g_score3F73CC, g_boostMsgRange, g_score3F73D4, g_score3F73D8;
extern float g_score3F73DC, g_score3F73E0, g_score3F73E4, g_slamBoostSeconds, g_score3F73F4, g_score3F73F0;
extern float g_tradeBoost, g_shuntBoost, g_boostEarnBase, g_takedownWindow, g_scoreWindow, g_score3F7408;
extern float g_takedownContactMin, g_takedownChainWindowA, g_takedownChainWindowB, g_score3F7418, g_score3F741C;
extern float g_takedownBoost, g_lapAwardBoostA, g_lapAwardBoostB, g_score3F73E8;
extern int   g_takedownPointMul, g_score3F7434, g_tradePoints, g_shuntPoints, g_score3F7440, g_tradePointsBonus;
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_aftertouchPoints, g_takedownSlamPoints;
extern int   g_score4A1E2C, g_awardValueC, g_awardValueB, g_lapAwardPointsB, g_score3F7480, g_lapLeadPoints;
extern int   g_slamPoints[4], g_slamPointsWeak[4], g_score3F7490[], g_oncomingAwards[], g_driftAwards[];
extern int   g_score3F74CC[], g_comboValues[], g_score3F74E4[], g_positionPoints[], g_takedownChainPoints[8];
extern int   g_3F7530[];
extern float g_scoreEvtVt3F7550_[], g_scoreEvtVt3F7560_[], g_scoreEvtVt3F7570_[], g_scoreEvtVt3F7580_[];
extern float g_scoreEvtVt3F758C_[], g_scoreEvtVt3F7598_[], g_scoreEvtVt3F75A4_[];
extern float g_score3F75B4, g_score3F75B8, g_score3F75BC, g_score3F75C0, g_score3F75C4, g_score3F75C8;
extern float g_comboBoostRate, g_score3F75D0;

// FUNCTION: 0x00190430
// Caller 0x1653D (CB3Game::LoadStep, before RegisterBoostBarTuning). Registers the score tuning
// block 0x3F73A0..0x3F75D0 with the ValueDB (named ResetPlayerSlotsB before p545).
void RegisterScoreTuning()
{
    RegisterScoreFloat(&g_score3F73A0, "Minimum Air Distance (Metres)", "Score/Boost/Air", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73A4, "Boost value per Air metre (Boost units)", "Score/Boost/Air", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingMinSpeed, "Minimum Oncoming Speed (MPH)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingMinTime, "Minimum Oncoming Distance (Metres)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingBoostRate, "Boost value per Oncoming metre (Boost units)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftMinSpeed, "Minimum Drift Speed (MPH)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftMinTime, "Minimum Drift Distance (Metres)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftBoostRate, "Boost value per Drift metre (Boost units)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearTrafficMargin, "Near Miss Distance (Metres)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73C4, "Minimum Near Miss Speed (MPH)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73C8, "Minimum Near Miss Chain Speed (MPH)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73CC, "Boost value per Near Miss (Boost units)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_boostMsgRange, "Near Miss Chain Time (Seconds)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73D4, "Crash Escape Radius", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73D8, "Time Between Crashing Near Misses (Seconds)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73DC, "Minimum Time Clear After Crash Escape", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73E0, "Minimum Crash Escape Speed (MPH)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73E4, "Boost value per Crash Escape (Boost units)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_slamBoostSeconds, "Boost value lost or gained per Slam (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73F4, "Boost value for rubbing (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73F0, "Min Contact Time For Rubbing (Seconds)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_tradeBoost, "Trading Paint Boost value (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_shuntBoost, "Boost Start Boost value (Boost units)", "Score/Boost/Boost Start", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_boostEarnBase, "Takedown Boost value (Boost units)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_scoreWindow, "Maximum Crash Wait Time (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F7408, "Maximum Crash Wait Time - No Slam (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownContactMin, "Minimum Collide Time to enable Takedown - No Slam (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownWindow, "Race Car Clear Wait Time (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownChainWindowA, "Time window for getting a double takedown(Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownChainWindowB, "Time window for getting a takedown spree (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F7418, "Time window for getting a double revenge takedown (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F741C, "Prop Hit Chain time (Seconds)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownBoost, "Prop Hit Boost value (Boost units)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_lapAwardBoostA, "Perfect Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_lapAwardBoostB, "Burnout Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F73E8, "Ratio of Boost Lost After Crash", "Score/Boost/Crashing", 0.0f, 1.0f, 0, 2);

    RegisterScoreInt(&g_takedownPointMul, "Prop Hit BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_score3F7434, "Rubbing BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_tradePoints, "Tradin' Paint BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_shuntPoints, "Boost Start BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_score3F7440, "Crash Escape BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_tradePointsBonus, "Burning Slam Extra BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapAwardPointsA, "Perfect Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownPoints, "Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_revengePoints, "Revenge Takedown Bonus BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_aftertouchPoints, "Psyche Out BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownSlamPoints, "Aftertouch Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_score4A1E2C, "No Mercy BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_awardValueC, "Denied (You Were Lucky) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_awardValueB, "Denied (Takedown Denied) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapAwardPointsB, "Burnout Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_score3F7480, "Near Miss BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapLeadPoints, "Leading Race At End Of Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(g_score3F7490, "Air Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_slamPoints, "Slam Type BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_slamPointsWeak, "Super Slam Type BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_oncomingAwards, "Oncoming Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_driftAwards, "Drift Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_tailgatePoints, "Tailgate Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_score3F74CC, "Rubbing Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_comboValues, "Grinding Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_score3F74E4, "Near Miss Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_positionPoints,"Take Race Position BP", "Score/Burnout Points", 5);
    RegisterScoreInt(g_takedownChainPoints, "Double Takedown BP", "Score/Burnout Points", 4);
    RegisterScoreInt((char *)g_takedownChainPoints + 0x10, "Takedown Spree BP", "Score/Burnout Points", 4);
    RegisterScoreInt((char *)g_takedownChainPoints + 0x20, "Double Revenge BP", "Score/Burnout Points", 2);
    RegisterScoreInt(g_3F7530, "Road Rage Takedown BP", "Score/Burnout Points", 8);

    RegisterScoreFloat(g_scoreEvtVt3F7550_, "Air Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_scoreEvtVt3F7560_, "Oncoming Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_scoreEvtVt3F7570_, "Drift Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_scoreEvtVt3F7580_, "Tailgate Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_scoreEvtVt3F758C_, "Rubbing Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_scoreEvtVt3F7598_, "Grinding Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_scoreEvtVt3F75A4_, "Near Miss Category Minima (Counts)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(&g_score3F75B4, "Max distance behind for tailgating (Metres)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75B8, "Min distance behind for psyche-out when tailgating (Metres)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75BC, "Cone angle behind for tailgating (Degrees)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75C0, "Extra boost per second", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75C4, "Minimum tailgating time to count as tailgating (Seconds)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75C8, "Minimum time to grind before scoring (Seconds)", "Score/Grinding", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_comboBoostRate, "Extra boost per second", "Score/Grinding", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_score3F75D0, "Distance Travelled Medals (Miles)", "Score/Distance Travelled", 0.0f, 0.0f, 3, 0);
}

// FUNCTION: 0x001941c0
// True if either racer has already met the other (flag byte per opposing slot at progress+0x5B9).
bool CRaceProgress::EitherMet(CRaceProgress *other)
{
    signed char otherSlot = RawAt<signed char>(RacerOf(other), 0x19BC);
    if (RawAt<char>(this, 0x5B9 + otherSlot) == 0) {
        signed char mySlot = RawAt<signed char>(RacerOf(this), 0x19BC);
        if (RawAt<char>(other, 0x5B9 + mySlot) == 0)
            return false;
    }
    return true;
}

// FUNCTION: 0x00197720
// Links this racer to `other` (racer): remembers it and the time it was seen.
void CRaceProgress::LinkRacer(CRacer *other)
{
    void *me = RacerOf(this);
    RawAt<bool>(me, 0x16B4) = true;
    RawAt<CRacer *>(me, 0x16B0) = other;
    RawAt<void *>(other, 0x16BC) = me;
    RawAt<float>(other, 0x16C0) = RawAt<float>(other, 0x10DC);
}

// FUNCTION: 0x00198190
// True while the race time is within `margin` of the mark at racer+0x1598 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkA(float margin)
{
    if (0.0f > (*(float *)(((char *) RacerOf(this)) + 0x1598))) {
        return false;
    }
    if (*(float *)(((char *) RacerOf(this)) + 0x10DC) > margin + (*(float *)(((char *) RacerOf(this)) + 0x1598))) {
        return false;
    }
    return true;
}

// FUNCTION: 0x001981d0
// True while the race time is within `margin` of the mark at racer+0x1690 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkB(float margin)
{
    if (!(((*(float *)(((char *) RacerOf(this)) + 0x1690) < 0.0f) || (*(float *)(((char *) RacerOf(this)) + 0x10DC) > *(float *)(0x1690 + ((char *) RacerOf(this))) + margin)) ? false : true)) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x00198210
// True while the race time is within `margin` of the mark at racer+0x1410 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkC(float margin)
{
    if (!((((*(float *)(((char *)(char *) RacerOf(this)) + 0x1410)) < 0.0f) || ((*(float *)(0x10DC + ((char *)(char *) RacerOf(this)))) > *(float *)(0x1410 + ((char *)(char *) RacerOf(this))) + margin)) ? false : true)) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x00194400 ?GetLapProgress@CRaceProgress@@QAEMXZ
// Plain copy of the header inline CRaceProgress::LapProgress (include/game/racers.h; R6e).
float CRaceProgress::GetLapProgress()
{
    if (lapStart == -1.0f)
        return 0.0f;
    return LapDistance() - lapStart;
}

// FUNCTION: 0x00190220 ?Prepare@CSnapshotBuffer@@
// Takes the snapshot buffer lock the first time a snapshot is received and resets the buffer.
bool CSnapshotBuffer::Prepare()
{
    if (hdr.state != 1)
        return false;
    f80 = hdr.f08;
    if (data == 0) {
        unsigned p = g_snapBufferLock.TryAcquire(g_localOwnerId);
        data = (void *)p;
        int limit = g_snapBufferLock.pad;
        f60 = 0;
        base = p;
        f70 = limit;
        f74 = 0;
        end = p;
        highWater = p;
    }
    return true;
}

// FUNCTION: 0x00190330
// Flags the slot in every connected player's record (+0x4D8D).
void __stdcall NetFlagSet_A(CNetSession *session, int slot, bool flag)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (flag)
                RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 4;
            else
                RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 2;
        }
}

// FUNCTION: 0x00190380
// Same for the +0x4D93 table.
void __stdcall NetFlagSet_B(CNetSession *session, int slot, bool flag)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (flag)
                RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 4;
            else
                RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 2;
        }
}

// ---- 0x192320: drops the ValueDB registration of the score tuning block (3F73A0..3F75D0) ----
extern float g_score3F73A0, g_score3F73A4;                  // 0x3F73A0, 0x3F73A4
extern float g_oncomingMinSpeed, g_oncomingMinTime, g_oncomingBoostRate;    // 0x3F73A8, 0x3F73AC, 0x3F73B0
extern float g_driftMinSpeed, g_driftMinTime, g_driftBoostRate;             // 0x3F73B4, 0x3F73B8, 0x3F73BC
extern float g_nearTrafficMargin;                           // 0x3F73C0
extern float g_score3F73C4, g_score3F73C8, g_score3F73CC;   // 0x3F73C4, 0x3F73C8, 0x3F73CC
extern float g_boostMsgRange;                               // 0x3F73D0
extern float g_score3F73D4, g_score3F73D8, g_score3F73DC;   // 0x3F73D4, 0x3F73D8, 0x3F73DC
extern float g_score3F73E0, g_score3F73E4;                  // 0x3F73E0, 0x3F73E4
extern float g_slamBoostSeconds;                            // 0x3F73EC
extern float g_score3F73F4, g_score3F73F0;                  // 0x3F73F4, 0x3F73F0
extern float g_tradeBoost, g_shuntBoost, g_boostEarnBase;   // 0x3F742C, 0x3F73F8, 0x3F73FC
extern float g_takedownWindow, g_scoreWindow, g_score3F7408, g_takedownContactMin;  // 0x3F7400, 0x3F7404, 0x3F7408, 0x3F740C
extern float g_takedownChainWindowA, g_takedownChainWindowB;    // 0x3F7410, 0x3F7414
extern float g_score3F7418, g_score3F741C;                  // 0x3F7418, 0x3F741C (60.0, 2.0)
extern float g_takedownBoost, g_lapAwardBoostA, g_lapAwardBoostB;   // 0x3F7420, 0x3F7424, 0x3F7428
extern float g_score3F73E8;                                 // 0x3F73E8 (0.5)
extern int   g_takedownPointMul, g_score3F7434;             // 0x3F7430, 0x3F7434
extern int   g_tradePoints, g_shuntPoints, g_score3F7440, g_tradePointsBonus;   // 0x3F7438, 0x3F743C, 0x3F7440, 0x3F7444
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_aftertouchPoints, g_takedownSlamPoints;
                                                            // 0x3F7468, 0x3F746C, 0x3F7470, 0x3F7474, 0x3F7478
extern int   g_score4A1E2C;                                 // 0x4A1E2C
extern int   g_awardValueC, g_awardValueB, g_lapAwardPointsB, g_score3F7480, g_lapLeadPoints;
                                                            // 0x3F7488, 0x3F748C, 0x3F747C, 0x3F7480, 0x3F7484
extern int   g_slamPoints[4], g_slamPointsWeak[4];          // 0x3F7448, 0x3F7458
extern int   g_score3F7490[], g_oncomingAwards[], g_driftAwards[];  // 0x3F7490, 0x3F74A0, 0x3F74B0
extern int   g_score3F74CC[], g_comboValues[], g_score3F74E4[], g_positionPoints[];  // 0x3F74CC, 0x3F74D8, 0x3F74E4, 0x3F74F4
extern int   g_takedownChainPoints[8];                      // 0x3F7508
extern int   g_3F7530[];                                    // 0x3F7530
extern float g_scoreEvtVt3F7550_[], g_scoreEvtVt3F7560_[], g_scoreEvtVt3F7570_[], g_scoreEvtVt3F7580_[];
extern float g_scoreEvtVt3F758C_[], g_scoreEvtVt3F7598_[], g_scoreEvtVt3F75A4_[];
extern float g_score3F75B4, g_score3F75B8, g_score3F75BC, g_score3F75C0, g_score3F75C4, g_score3F75C8;
                                                            // 0x3F75B4 .. 0x3F75C8
extern float g_comboBoostRate, g_score3F75D0;               // 0x3F75CC, 0x3F75D0

// FUNCTION: 0x00192320
// Caller 0x1564B2 (shutdown, just before UnregisterBoostBarTuning): one UnregisterValue per tuning variable.
void UnregisterScoreTuning()
{
    UnregisterValue(&g_score3F73A0);
    UnregisterValue(&g_score3F73A4);
    UnregisterValue(&g_oncomingMinSpeed);
    UnregisterValue(&g_oncomingMinTime);
    UnregisterValue(&g_oncomingBoostRate);
    UnregisterValue(&g_driftMinSpeed);
    UnregisterValue(&g_driftMinTime);
    UnregisterValue(&g_driftBoostRate);
    UnregisterValue(&g_nearTrafficMargin);
    UnregisterValue(&g_score3F73C4);
    UnregisterValue(&g_score3F73C8);
    UnregisterValue(&g_score3F73CC);
    UnregisterValue(&g_boostMsgRange);
    UnregisterValue(&g_score3F73D4);
    UnregisterValue(&g_score3F73D8);
    UnregisterValue(&g_score3F73DC);
    UnregisterValue(&g_score3F73E0);
    UnregisterValue(&g_score3F73E4);
    UnregisterValue(&g_slamBoostSeconds);
    UnregisterValue(&g_score3F73F4);
    UnregisterValue(&g_score3F73F0);
    UnregisterValue(&g_tradeBoost);
    UnregisterValue(&g_shuntBoost);
    UnregisterValue(&g_boostEarnBase);
    UnregisterValue(&g_takedownWindow);
    UnregisterValue(&g_scoreWindow);
    UnregisterValue(&g_score3F7408);
    UnregisterValue(&g_takedownContactMin);
    UnregisterValue(&g_takedownChainWindowA);
    UnregisterValue(&g_takedownChainWindowB);
    UnregisterValue(&g_score3F7418);
    UnregisterValue(&g_score3F741C);
    UnregisterValue(&g_takedownBoost);
    UnregisterValue(&g_lapAwardBoostA);
    UnregisterValue(&g_lapAwardBoostB);
    UnregisterValue(&g_score3F73E8);
    UnregisterValue(&g_takedownPointMul);
    UnregisterValue(&g_score3F7434);
    UnregisterValue(&g_tradePoints);
    UnregisterValue(&g_shuntPoints);
    UnregisterValue(&g_score3F7440);
    UnregisterValue(&g_tradePointsBonus);
    UnregisterValue(&g_lapAwardPointsA);
    UnregisterValue(&g_takedownPoints);
    UnregisterValue(&g_revengePoints);
    UnregisterValue(&g_aftertouchPoints);
    UnregisterValue(&g_takedownSlamPoints);
    UnregisterValue(&g_score4A1E2C);
    UnregisterValue(&g_awardValueC);
    UnregisterValue(&g_awardValueB);
    UnregisterValue(&g_lapAwardPointsB);
    UnregisterValue(&g_score3F7480);
    UnregisterValue(&g_lapLeadPoints);
    UnregisterValue(g_slamPoints);
    UnregisterValue(g_slamPointsWeak);
    UnregisterValue(g_score3F7490);
    UnregisterValue(g_oncomingAwards);
    UnregisterValue(g_driftAwards);
    UnregisterValue(g_tailgatePoints);
    UnregisterValue(g_score3F74CC);
    UnregisterValue(g_comboValues);
    UnregisterValue(g_score3F74E4);
    UnregisterValue(g_positionPoints);
    UnregisterValue(g_takedownChainPoints);
    UnregisterValue((char *)g_takedownChainPoints + 0x10);
    UnregisterValue((char *)g_takedownChainPoints + 0x20);
    UnregisterValue(g_3F7530);
    UnregisterValue(g_scoreEvtVt3F7550_);
    UnregisterValue(g_scoreEvtVt3F7560_);
    UnregisterValue(g_scoreEvtVt3F7570_);
    UnregisterValue(g_scoreEvtVt3F7580_);
    UnregisterValue(g_scoreEvtVt3F758C_);
    UnregisterValue(g_scoreEvtVt3F7598_);
    UnregisterValue(g_scoreEvtVt3F75A4_);
    UnregisterValue(&g_score3F75B4);
    UnregisterValue(&g_score3F75B8);
    UnregisterValue(&g_score3F75BC);
    UnregisterValue(&g_score3F75C0);
    UnregisterValue(&g_score3F75C4);
    UnregisterValue(&g_score3F75C8);
    UnregisterValue(&g_comboBoostRate);
    UnregisterValue(&g_score3F75D0);
}

// FUNCTION: 0x00192d20
// Records a new value and, if it reached a higher threshold than the current level, moves up.
CThresholdTracker *ThresholdUpdate(CThresholdTracker *t, float v)
{
    CThresholdTracker &self = *t;
    self.prevValue = self.value;
    self.value = v;
    self.stamp = self.owner->time;
    int n = self.count;
    if (self.level < n - 1 && n != 0) {
        const float *p = self.thresholds + n;
        do {
            p--;
            n--;
            if (*p <= v) {
                self.prevLevel = self.level;
                self.level = (signed char)n;
                break;
            }
        } while (n != 0);
    }
    return t;
}

// FUNCTION: 0x001979e0
void ScoreMarkMet(CRaceProgress *progress, CRacer *other)
{
    if (progress->state != 3 && RawAt<char>(RacerOf(progress), 0x18FA) == 0) {
        RawAt<char>(progress, 0x55E + RawAt<signed char>(other, 0x19BC)) = 1;
        RawAt<int>(progress, 0x510 + RawAt<signed char>(other, 0x19BC) * 4) = RawAt<int>(progress, 0xC);
    }
}

// FUNCTION: 0x00197680 RegisterNetworkSlam
// The first stack argument is the other racer's CRaceProgress ([esp+4], read at +0xC8), the second a value passed
// through to SlamImpl, as the net callers at 0x102A86.. push them (esc223). esc226: MATCH once SlamImpl is declared
// (other, mine, arg, flag) with its register param `mine` second (all 12 orders of this declaration kept 18 with
// the old SlamImpl order; (other, arg, flag, mine) 18, (mine, ...) 29, (other, arg, mine, flag) 22) and `value`
// pinned to the stack like TradingPaint's `arg` (without it LTCG passes it in ECX: ret 4, 5).
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, CRaceProgress *other, int value)
{
    CONV_STACK(value);
    SlamImpl(g_slotCars[RawAt<CRacer *>(other, 0xC8)->progress.slot].car, g_slotCars[racer->progress.slot].car,
             value, flag);
}

// FUNCTION: 0x001976d0 RegisterNetworkTradingPaint
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, int arg)
{
    CONV_STACK(arg);
    TradingPaintImpl(g_slotCars[RawAt<CRacer *>(other, 0xC8)->progress.slot].car, g_slotCars[racer->progress.slot].car, MeetArg(arg), MeetFlag(flag));
}

// Score object view for the gate checks (the CB3Score fields at +0x290..+0x2E8).
struct CScoreGateState
{
    char           pad000[0x294];
    CScoreGateRef *ref294;              // +0x294
    char           pad298[0x2A0 - 0x298];
    CMoveSegment   seg;                 // +0x2A0
    char           pad2C0[0x2DC - 0x2C0];
    int            count;               // +0x2DC
    int            lapSlots;            // +0x2E0
    CScoreGateRef *refs;                // +0x2E4
    int            record[8];           // +0x2E8
};

// FUNCTION: 0x00194550
void ScoreGateCheckA(CRaceProgress *s)
{
    CScoreGateState *g = (CScoreGateState *)s;
    if (g->ref294 && CrossedGate(g->ref294, &g->seg)) {
        if (s->lap >= 0)
            g->record[((g->lapSlots + 1) * s->lap + g->count) % 8] = RawAt<int>(s, 0xC);
        ScoreLapEvent(s);
    }
}

// FUNCTION: 0x001945a0
void ScoreGateCheckB(CRaceProgress *s)
{
    CScoreGateState *g = (CScoreGateState *)s;
    if (g->refs) {
        int c = g->count;
        if (CrossedGate(&g->refs[c], &g->seg)) {
            if (s->lap >= 0)
                g->record[((g->lapSlots + 1) * s->lap + c) % 8] = RawAt<int>(s, 0xC);
            g->count++;
        }
    }
}

// 0x197430 (esi = progress, record on the stack, ret 4; not decompiled) and 0x17ABB0 (esi = effect,
// edi = result; fx_001.cpp, not decompiled).
void __stdcall UpdateTakeDownStats(CRaceProgress *progress, CRaceResult *record);
void FxBeginResult(const CRaceResult *result, void *effect);

struct CResultRecord
{
    char a, b;
    int  c, d, e;
};

static inline void CopyResult16(void *dst, const void *src)
{
    const int *s = (const int *)src;
    int *d = (int *)dst;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
}

// FUNCTION: 0x00197750
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress)
{
    if (RawAt<char>(progress, 0x11E) != 0 && RawAt<char>(progress, 0x121) == 0)
        RawAt<char>(progress, 0x11F) = 1;
    if (RawAt<int>(progress, 0x27C) == 3)
        return;
    CResultRecord *rec = &RawAt<CResultRecord>(progress, 0x308);
    if (result == 0) {
        rec->a = 0;
        RawAt<char>(progress, 0x309) = 0;
        RawAt<int>(progress, 0x30C) = 0;
        RawAt<int>(progress, 0x310) = 0;
        RawAt<int>(progress, 0x314) = 0;
    } else {
        *rec = *(const CResultRecord *)result;
    }
    UpdateTakeDownStats(progress, (CRaceResult *)rec);
    int takedowns = RawAt<int>(progress, 0x338);
    int total = RawAt<int>(progress, 0x9C);
    void *effect = RawAt<void *>(progress, 0x278);
    RawAt<int>(progress, 0x338) = takedowns + 1;
    RawAt<int>(progress, 0x9C) = total + 1;
    RawAt<int>(progress, 0x33C) = RawAt<int>(progress, 0xC);
    RawAt<char>(progress, 0x2D6) = 0;
    RawAt<char>(progress, 0x2D4) = 0;
    if (effect)
        FxBeginResult(result, effect);
    RawAt<int>(progress, 0x254) = 0;
    RawAt<int>(progress, 0x258) = 0;
    RawAt<float>(progress, 0x25C) = 0.0f;
    RawAt<char>(progress, 0x134) = 0;
    RawAt<char>(progress, 0x135) = 0;
}

// FUNCTION: 0x00194380
// Distance covered so far: the split position, plus whole laps for a circuit.
float CRaceProgress::LapDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = sp[split - 1].distance;
    float seg = sp[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * seg + start;
    return RaceLength(RawAt<int>(this, 0x350) + 1) + (splitFrac * seg + start);
}

// FUNCTION: 0x00194430
// Fraction of the race run, from the lap distance.
float CRaceProgress::LapFraction()
{
    if (lapStart != -1.0f && numLaps > 0)
        return LapProgress() / RaceLength(numLaps);
    return 0.0f;
}

// FUNCTION: 0x00198f90
// Truncates a race time to hundredths of a second (FLT_MAX and 0 pass through).
// t / 60 and t * (1/60) both compile to a multiply but are not CSE'd: the game recomputes the minutes.
float TruncateTimeToHundredths(float t)
{
    if (t == 3.402823466e+38f || t == 0.0f)
        return t;
    float rest = t - (float)(int)(t / 60.0f) * 60.0f;
    int secs = (int)rest;
    int cs = (int)((rest - (float)secs) * 100.0f) % 100;
    return (float)cs / 100.0f + ((float)(int)(t * (1.0f / 60.0f)) * 60.0f + (float)secs);
}


// FUNCTION: 0x00199020
// Resets the award state for a racer and parks the pending award at 0xD1.
void ScoreComboAttach(CScoreCombo *combo, CRacer *racer)
{
    combo->m_racer = racer;
    combo->m_award = 0;
    combo->m_awardValue = 0;
    combo->m_awardTime = 0.0f;
    RawAt<int>(combo, 0x13C) = 0;
    combo->m_showAward = false;
    combo->m_11 = false;
    RawAt<int>(combo, 0x14C) = 0xC4;
    combo->m_variant = 0;
    CScoreCombo *c = ScoreComboReset(combo);
    RawAt<int>(c, 0x140) = 0xD1;
    RawAt<float>(c, 0x144) = -1.0f;
}

// FUNCTION: 0x001992f0
// True for the awards that are not one of the listed special messages.
bool ScoreAwardIsPlain(int msg)
{
    if (msg == 0xC5 || msg == 0xC6 || msg == 0xC7)
        return false;
    if (msg >= 0x93 && msg <= 0xC4)
        return false;
    if (msg == 0x85 || msg == 0x86 || msg == 0x7E || msg == 0x7D || msg == 0x7C || msg == 0x7B
        || msg == 0x7A || msg == 0x76 || msg == 0x77 || msg == 0x78)
        return false;
    return true;
}

// Posts the tailgating award for the tracker's current step and credits its points.
// FUNCTION: 0x00199460
void ScoreTailgateAward(CScoreCombo *combo, void *tracker)
{
    int step = RawAt<signed char>(tracker, 0x11);
    if (step == -1)
        return;
    int points = g_tailgatePoints[step];
    combo->Post(g_tailgateMessage[step], points, 1, false);
    CRaceProgress *progress = &combo->m_racer->progress;
    if (g_game.current->mode->ScoreFlags() & 1) {
        int n = (int)(float)points;
        ProgressPointsA(progress) += n;
        RawAt<int>(progress, 0xB0) += n;
    }
}

// ---- p81_score batch ----
extern float g_scoreWindow;             // 0x003F7404 (1.0)
extern float g_takedownBoost;           // 0x003F7420 (3.0)
extern int   g_takedownPointMul;        // 0x003F7430 (10)
extern int   g_awardValueC;             // 0x003F7488 (15)
extern int   g_awardValueB;             // 0x003F748C (10)
void __fastcall Func_197920(CRaceProgress *progress, int arg);
// FUNCTION: 0x001942f0
// esc562: 4 -> MATCH as a member function with this = x (CRaceProgress::RacerAhead, game/racers.h since esc564; esc562
// used a TU-local view; the driver calls a->RacerAhead(b)): both racer pointers load before the slot byte, dl = x, as in the game. Free-function forms tried in
// esc562, all 4-5 or worse: `y < x`, `<=`/`>=` with swapped returns, parentheses, int casts, bool local, `!= 0`,
// `&x &&`, a forceinline (b, a) helper, (y, x) parameter copies, racer locals at the top, an inline (y, x) body.
// History (esc317 class: load order + regalloc in the slot compare (skip); esc317 tried: forceinline SlotAhead(a, b) helper in the if (4) / returned directly (27), typed CRacer::progress.slot (4), (int) difference > 0 (21), racer pointer array (73); esc268:declared (y, x) (x second) this body gives the game's slot block exactly (both racer pointers first, dl = x, setg) but x/y homes swap to ESI/EDI (8 regalloc only); `y < x` with (x, y) loads both first but keeps dl = y/setl (5); use-count tweaks did not move the homes; esc252 29 -> 4 (ddc's form): `if (y > x) return false; else if (slot compare) return true; else return false;`, `if (d >= half) return false; return true;` and `if (!(d < 0 && d >= -half)) return true; else return false;` give the game's block layout; left: the game loads both racer pointers before the slot byte (racer locals, y first, change nothing; a direct bool return 27); before esc252: block layout: orig puts the shared `xor al,al; ret` right after the 2nd frac compare and the slot compare after it, ours moves the false-return to the end; tried: early returns, if(c)return true forms, !(y>x) nesting; m35: `if (y>x) return false; return slot compare`, return d<half / d<-half forms: 27-35 diff lines, worse; esc150: racer pointer locals (29), slot compare swapped y<x (30), signed char pointer locals (29), `if (y>x) return false` + if-return slot (29), one result variable (51), goto to a shared false label (50); the slot loads' order (game loads both racers before the byte) also stays; best score 29)
// True if the racer x is ahead of racer y (this=none: x=EDI, y=ESI). Splits are compared with
// wrap-around over half the split count on a circuit.
bool CRaceProgress::RacerAhead(CRaceProgress *y)
{
    CRaceProgress *x = this;
    int half = g_raceState.numSplits / 2;
    int d = x->split - y->split;
    if (d == 0) {
        if (x->splitFrac > y->splitFrac)
            return true;
        if (y->splitFrac > x->splitFrac)
            return false;
        else if (RawAt<signed char>(RacerOf(x), 0x19BC) > RawAt<signed char>(RacerOf(y), 0x19BC))
            return true;
        else
            return false;
    }
    if (g_raceState.pointToPoint)
        return d > 0;
    if (d > 0) {
        if (d >= half)
            return false;
        return true;
    }
    if (!(d < 0 && d >= -half))
        return true;
    else
        return false;
}

// FUNCTION: 0x00197a20
// A takedown-style event for the racer: bumps the counters, adds boost and (when the mode scores)
// points. progress=EDI. esc246 (ddc body): the time copied as an int, the streak computed into a local
// before the stores, and the work inside `if (state != 3)` (the int *c forms all stayed at score 6).
void ScoreTakedownEvent(CRaceProgress *p)
{
    if (p->state != 3) {
        if (RacerNoAwards((CRacer *)RacerOf(p)))
            return;
        int streak = RawAt<int>(p, 0x590) + 1;
        RawAt<int>(p, 0x58C) = *(int *)&p->time;
        RawAt<int>(p, 0x588) = RawAt<int>(p, 0x588) + 1;
        RawAt<int>(p, 0x590) = streak;
        if (RawAt<int>(p, 0x590) > RawAt<int>(p, 0x594))
            RawAt<int>(p, 0x594) = RawAt<int>(p, 0x590);
        p->boostBar.Add(g_takedownBoost);
        int n = RawAt<int>(p, 0x590) * g_takedownPointMul;
        if (g_game.current->mode->ScoreFlags() & 1) {
            int pts = (int)(float)n;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB8) += pts;
        }
    }
}

// FUNCTION: 0x00199be0
// Posts award 0x35 (value g_awardValueB). this=ESI.
void ScoreComboPostB(CScoreCombo *combo)
{
    combo->Post(0x35, g_awardValueB, 1, false);
}

// FUNCTION: 0x00199ca0
// Posts award 0x36 (value g_awardValueC). this=ESI.
void ScoreComboPostC(CScoreCombo *combo)
{
    combo->Post(0x36, g_awardValueC, 1, false);
}

// FUNCTION: 0x00197920 ?Func_197920@@YIXPAUCRaceProgress@@H@Z
// esc82: the window test is `!(time > field + g)` with the field read twice (no local): a `mark` local
// gives `g + mark` into a new XMM register; `t <= lim` gives comiss lim,[time] / jb.
// Remembers `arg`'s attacker id in the per-racer slot table (8 entries at +0x3E8, time at +0x3F0).
void __fastcall Func_197920(CRaceProgress *p, int arg)
{
    if (p->state == 3)
        return;
    if (RacerNoAwards((CRacer *)RacerOf(p)))
        return;
    if (RawAt<float>(p, 0x5F0) != -1.0f) {
        if (!(p->time > RawAt<float>(p, 0x5F0) + g_scoreWindow) && RawAt<int>(p, 0x5EC) != 0) {
            RawAt<bool>(p, 0x5E5) = true;
            RawAt<bool>(p, 0x5E6) = true;
            RawAt<float>(p, 0x5E8) = p->time;
        }
    }
    char *other = RawAt<char *>((void *)arg, 0x10C);
    if (other)
        arg = (int)other;
    unsigned char id = RawAt<unsigned char>((void *)arg, 0x177);
    int i;
    for (i = 0; i < 8; i++) {
        if (RawAt<unsigned char>(p, 0x3E8 + i) == id) {
            RawAt<unsigned char>(p, 0x410 + i) = 0;
            return;
        }
    }
    for (i = 0; i < 8; i++) {
        if (RawAt<unsigned char>(p, 0x3E8 + i) == 0xFF) {
            RawAt<unsigned char>(p, 0x3E8 + i) = id;
            RawAt<float>(p, 0x3F0 + i * 4) = p->time;
            RawAt<unsigned char>(p, 0x410 + i) = 0;
            return;
        }
    }
}

// FUNCTION: 0x00194490
// Starts a new lap measurement: remembers the current distance as the lap start (once the gate,
// if any, has been crossed). progress=ESI.
void ProgressStartLap(CRaceProgress *p)
{
    if (RawAt<void *>(p, 0x290)
        && !CrossedGate((const CScoreGateRef *)RawAt<void *>(p, 0x290), (const CMoveSegment *)((char *)p + 0x2A0)))
        return;
    float pos;
    if (g_raceState.numSplits == 0) {
        pos = 0.0f;
    } else {
        CSplit *sp = g_raceState.splits;
        float start = 0.0f;
        if (p->split)
            start = sp[p->split - 1].distance;
        float seg = sp[p->split].distance - start;
        if (g_raceState.pointToPoint)
            pos = p->splitFrac * seg + start;
        else
            pos = RaceLength(RawAt<int>(p, 0x350) + 1) + (p->splitFrac * seg + start);
    }
    RawAt<float>(p, 0x2CC) = p->time;
    bool flag = RawAt<bool>(p, 0x11E);
    p->lapStart = pos;
    p->lap = 0;
    RawAt<bool>(p, 0x2D4) = true;
    if (flag)
        RawAt<bool>(p, 0x2D6) = true;
}

// ---- p107_score ----
#include "vehicle/raceresults.h"
#include <float.h>

// The session's scoring interface at g_session+0x1B8 (only slot 16 is used here).
class ISessionScoring
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual int CountsScore();
    virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20();
    virtual void V21(); virtual void V22();
    virtual void Hit(CRacer *victim, CRacer *attacker);     // slot 23 (0x5C)
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42();
    virtual float ScoreScale();                             // slot 43 (0xAC)
};
static inline ISessionScoring *SessionScoring() { return RawAt<ISessionScoring *>(g_session, 0x1B8); }

extern int g_positionPoints[];                  // 0x003F74F4
void ProgressReplayHook(CRaceProgress *p);      // 0x198390 (this=EAX)
#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C

// FUNCTION: 0x00197180
// Awards the points for each position gained since the last update. progress=stack, ret 4.
void __stdcall ScorePositionAwards(CRaceProgress *p)
{
    while (RawAt<int>(p, 0x44) > p->rank) {
        int n = --RawAt<int>(p, 0x44);
        if (g_raceState.numRemote > 0 || g_raceState.numLocal > 1) {
            int value = g_positionPoints[n - 1];
            if (SessionScoring()->CountsScore() & 1) {
                int pts = (int)(float)value;
                ProgressPointsA(p) += pts;
                RawAt<int>(p, 0xB8) += pts;
            }
            if (SessionScoring()->CountsScore() & 1) {
                int msg;
                if (RawAt<int>(p, 0x44) == 5)
                    msg = 0x7A;
                else if (RawAt<int>(p, 0x44) == 4)
                    msg = 0x7B;
                else if (RawAt<int>(p, 0x44) == 3)
                    msg = 0x7C;
                else
                    msg = 0x7D + (RawAt<int>(p, 0x44) != 2);
                ((CScoreCombo *)((char *)p + 0x124))->Post(msg, value, 1, false);
            }
            RawAt<int>(p, 0x48) = RawAt<int>(p, 0xC);
        }
    }
}

// FUNCTION: 0x00197840 Func_197840
// Clears the per-lap score state. progress=ESI.
void Func_197840(CRaceProgress *p)
{
    void *car = RawAt<void *>(p, 0x278);
    if (car)
        RawAt<bool>(car, 0x119) = true;
    if (p->state == 3)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        RawAt<float>(p, 0x4D8 + i * 4) = -1.0f;
        RawAt<bool>(p, 0x4F0 + i) = false;
        RawAt<bool>(p, 0x4F6 + i) = false;
    }
    RawAt<float>(p, 0x340) = p->time;
    RawAt<bool>(p, 0x506) = false;
    RawAt<bool>(p, 0x2D6) = false;
    RawAt<bool>(p, 0x2D4) = false;
    RawAt<bool>(p, 0x5BF) = false;
    RawAt<float>(p, 0x5C0) = -1.0f;
    RawAt<float>(p, 0x4C8) = -1.0f;
    RawAt<float>(p, 0x4BC) = -1.0f;
    RawAt<bool>(p, 0x5E4) = false;
    RawAt<bool>(p, 0x5E5) = false;
    RawAt<bool>(p, 0x5E6) = false;
    RawAt<bool>(p, 0x504) = false;
    RawAt<bool>(p, 0x505) = false;
    RawAt<int>(p, 0x508) = 0;
    ScoreComboReset((CScoreCombo *)((char *)p + 0x124));
    RawAt<int>(p, 0x5EC) = 0;
    RawAt<float>(p, 0x5F0) = -1.0f;
}

// FUNCTION: 0x00195ce0
// Pays out the pending takedown awards once the window has closed. progress=EDI.
void ScoreWindowAwards(CRaceProgress *p)
{
    if (!RawAt<bool>(p, 0x5E5))
        return;
    if (RawAt<float>(p, 0x5F0) == -1.0f)
        return;
    float lim = g_scoreWindow + RawAt<float>(p, 0x5F0);
    if (p->time > lim)
        return;
    char *victim = RawAt<char *>(p, 0x5EC);
    if (!victim)
        return;
    if (RawAt<bool>(p, 0x5E6)) {
        ScoreComboPostC((CScoreCombo *)((char *)p + 0x124));
        int value = g_awardValueC;
        if (SessionScoring()->CountsScore() & 1) {
            int pts = (int)(float)value;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB0) += pts;
        }
    }
    ScoreComboPostB((CScoreCombo *)(victim + 0x11F4));
    int value = g_awardValueB;
    if (SessionScoring()->CountsScore() & 1) {
        int pts = (int)(float)value;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB0) += pts;
    }
    RawAt<bool>(p, 0x5E5) = false;
    RawAt<bool>(p, 0x5E6) = false;
}

// FUNCTION: 0x00194200 ?IsAheadOf@CRaceProgress@@QBE_NPBU1@@Z
// Whether this (`a`, EDX) is ahead of `b` (ECX). The game calls it as a member (ECX set before EDX at
// every site: esc293); it was the free __fastcall RaceProgressAhead(b, a) here, which left the member
// undefined in the MVP link (the IsAheadOf trap).
bool CRaceProgress::IsAheadOf(const CRaceProgress *b) const
{
    const CRaceProgress *a = this;
    if (a->state == 3 && RawAt<int>((void *)a, 8) == 1) {
        if (b->state == 3 && RawAt<int>((void *)b, 8) == 1)
        {
            if (RawAt<short>(RacerOf((CRaceProgress *)a), 0x16D0) < RawAt<short>(RacerOf((CRaceProgress *)b), 0x16D0))
                return true;
            return false;
        }
        return true;
    }
    if (b->state == 3 && RawAt<int>((void *)b, 8) == 1)
        return false;
    void *rb = RacerOf((CRaceProgress *)b);
    void *ra = RacerOf((CRaceProgress *)a);
    bool fa = RawAt<bool>(ra, 0x19A8);
    if (fa != RawAt<bool>(rb, 0x19A8))
        return fa;
    if (RawAt<int>((void *)a, 0x350) > RawAt<int>((void *)b, 0x350))
        return true;
    if (RawAt<int>((void *)a, 0x350) < RawAt<int>((void *)b, 0x350))
        return false;
    if (a->split > b->split)
        return true;
    if (a->split < b->split)
        return false;
    if (a->splitFrac > b->splitFrac)
        return true;
    if (b->splitFrac > a->splitFrac)
        return false;
    if (RawAt<signed char>(ra, 0x19BC) > RawAt<signed char>(rb, 0x19BC))
        return true;
    return false;
}

// FUNCTION: 0x00197ea0 Func_197EA0
// Registers a rear-end hit of racer a on racer b when both are fast enough (a=ECX, b=EAX).
bool Func_197EA0(CRacer *a, CRacer *b)
{
    if (RawAt<int>(a, 0x134C) == 3 || RawAt<int>(b, 0x134C) == 3)
        return false;
    if (RawAt<float>(g_slotCars[RawAt<signed char>(a, 0x19BC)].car, 0xBC) * g_k38994C < 40.0f)
        return false;
    if (RawAt<float>(g_slotCars[RawAt<signed char>(b, 0x19BC)].car, 0xBC) * g_k38994C < 40.0f)
        return false;
    RawAt<bool>(a, 0x16B4) = true;
    RawAt<CRacer *>(a, 0x16B0) = b;
    int t = RawAt<int>(b, 0x10DC);
    RawAt<CRacer *>(b, 0x16BC) = a;
    RawAt<int>(b, 0x16C0) = t;
    if (RawAt<int>(a, 0x1920) == 2 && RawAt<int>(b, 0x1920) == 0)
        NetFlag10_A(&g_netSession, RawAt<signed char>(a, 0x19BC));
    else if (RawAt<int>(a, 0x1920) == 0 && RawAt<int>(b, 0x1920) == 2)
        NetFlag10_B(&g_netSession, RawAt<signed char>(b, 0x19BC));
    return true;
}

// FUNCTION: 0x001986a0 ?Func_1986A0@CRaceProgress@@QAEXH@Z
// Ends the racer's race for `reason` (1 = finished, 2/3 = out). this=ESI, reason on the stack.
void CRaceProgress::Func_1986A0(int reason)
{
    RawAt < int > (this, 8) = reason;
    state = 3;
    if (g_game.IsShowingReplay() && !g_64B30C)
        if (!g_64B30C) {
            ProgressReplayHook(this);
        }
    if (!finished) {
        if (reason == 1) {
            if (RawAt < int > (RacerOf(this), 0x1920) == 0) {
                RawAt < bool > (this, 0xA2) = true;
            }
        }
    }
    if (g_game.IsShowingReplay()) {
        if (!g_64B30C) {
            int v = (int) RawAt < int > (this, 0x98);
            int bronze = (int) RawAt < float > (g_735524, 0x3A8);
            int silver = (int) RawAt < float > (g_735524, 0x3A4);
            if (v >= ((int) RawAt < float > (g_735524, 0x3A0))) {
                RawAt < int > (this, 0x78) = 2;
            } else if (v >= silver)
                RawAt < int > (this, 0x78) = 1;
            else
                RawAt < int > (this, 0x78) = (v >= bronze) ? 0 : 4;
        }
    }
    if (reason == 2 || reason == 3) {
        time = FLT_MAX;
        if (RawAt < int > (this, 0x18) == 0)
            RawAt < float > (this, 0x3C) = FLT_MAX;
        if (!finished)
            retired = true;
    }
}

// ---- p113_score ----
#include "debug/entitymgr.h"
extern float g_shuntBoost;                      // 0x003F73F8 (50.0)
extern int   g_shuntPoints;                     // 0x003F743C (50)
void ScoreComboExpire(CScoreCombo *combo);      // 0x1991B0 (this=EAX)

struct SComboSlot { float a; int b; unsigned c[6]; };   // one 0x20-byte history entry

// FUNCTION: 0x001991f0
// Clears the combo state: history table back to -1 and every timer disarmed. this=EAX, returned.
// esc246 (ddc body): counted for loops for the history (an inner j<6 loop of -1.0f) and the six timers at
// +0xF8; the do/while with unrolled stores strength-reduced two pointers.
CScoreCombo *ScoreComboReset(CScoreCombo *combo)
{
    SComboSlot *slot = (SComboSlot *)((char *)combo + 0x14);
    for (int i = 0; i < 6; i++, slot++) {
        slot->b = 0;
        slot->a = -1.0f;
        for (int j = 0; j < 6; j++)
            ((float *)slot->c)[j] = -1.0f;
    }
    combo->m_lastEvent = 0;
    combo->m_d8 = -1.0f;
    combo->m_lastTime = -1.0f;
    RawAt<int>(combo, 0xE0) = 7;
    combo->m_kind = 0;
    combo->m_count = 0;
    combo->m_eb = false;
    combo->m_f0 = 0;
    combo->m_f4 = -1.0f;
    RawAt<int>(combo, 0x00) = 0;
    RawAt<bool>(combo, 0x04) = false;
    RawAt<bool>(combo, 0x05) = false;
    RawAt<bool>(combo, 0x06) = false;
    RawAt<bool>(combo, 0x07) = false;
    RawAt<bool>(combo, 0x09) = false;
    RawAt<int>(combo, 0x0C) = 0;
    RawAt<float>(combo, 0x110) = -1.0f;
    RawAt<int>(combo, 0x114) = 0;
    RawAt<float>(combo, 0x118) = -1.0f;
    RawAt<int>(combo, 0x11C) = 0;
    RawAt<float>(combo, 0x120) = -1.0f;
    RawAt<int>(combo, 0x124) = 0;
    RawAt<int>(combo, 0x128) = 0;
    for (int k = 0; k < 6; k++)
        (&RawAt<float>(combo, 0xF8))[k] = -1.0f;
    return combo;
}

#pragma inline_depth(0)
// FUNCTION: 0x00197ad0
// Awards a shunt: boost, points (when the mode scores) and the pending "shunt" award. progress=EDI.
void ScoreShuntAward(CRaceProgress *p)
{
    if (p->state != 3) {
        p->boostBar.Add(g_shuntBoost);
        int pts = g_shuntPoints;
        if ((*(ISessionScoring * *)((char *)g_session + 0x1B8))->CountsScore() & 1) {
            int n = (int)(float) pts;
            int *pb = (int *)(0xB8 + (char *)p);
            int *pa = (int *)((char *)p + 0x4C);
            *pa += n;
            *pb += n;
        }
        pts = g_shuntPoints;
        if (!g_game.IsShowingReplay()) {
            if ((*(int *)(0x254 + (char *)p)) > 0x79) {
                if (1 & (*(ISessionScoring * *)((char *)g_session + 0x1B8))->CountsScore()) {
                    (*(int *)((char *)p + 0x258)) = Max(pts, (*(int *)((char *)p + 0x258)));
                    return;
                } else {
                    return;
                }
            }
            (*(bool *)((char *)p + 0x135)) = false;
            if (*((const char *)(*(CRacer * *)((char *)p + 0x26C)) + 0x18FA))
                return;
            if (!((*(ISessionScoring * *)((char *)g_session + 0x1B8))->CountsScore() & 1))
                pts = 0;
            (*(int *)((char *)p + 0x254)) = 0x79;
            (*(int *)((char *)p + 0x258)) = Max(pts, (*(int *)((char *)p + 0x258)));
            (*(int *)((char *)p + 0x25C)) = *(int *)((char *)(*(CRacer * *)((char *)p + 0x26C)) + 0x10DC);
            (*(bool *)((char *)p + 0x134)) = true;
        }
    }
}
#pragma inline_depth()

// The per-racer award tracker at racer+0x13D8 (0x1994D0: this=ECX, four stack arguments, ret 0x10): the last hit
// on this racer. Credit (end of this file) reads it for the takedown kind.
struct CAwardTracker
{
    bool  m_byRacer;                    // +0x00 the hit came from a racer (signature takedown zones)
    bool  m_byTraffic;                  // +0x01 the hit came from a traffic car (m_08 = its driver record)
    char  m_pad02[0x08 - 0x02];
    char *m_08;                         // +0x08 the hitter (CB3TrafficVehicle record when m_byTraffic)

    void Credit(CScoreCombo *combo, CRacer *racer, unsigned char flagA, unsigned char flagB);
};

// FUNCTION: 0x00198e60 (m8r 9 -> MATCH, about 100 forms: the plain order (+0x500 store before the levels load) with the hit count
// read through volatile, then an equal-arm use of `i` for the registers. History: 9; m4b unchanged, 12 forms with the increment in a local and volatile accesses: 31-78;m1b unchanged, ~95 forms: equal-arm ternaries on the loads turn the registers step by step, down to 7 with a volatile store of +0x500 (not kept: the +0x68 load still comes before that store); k1a unchanged, 24 forms with the counter at +0x68 as an object with an inlined Add: 56-89; i3a unchanged, 405 generated forms; h15a 14 -> 9: the hit counter and the +0x500 store last (148 of 325 orders of the five statements built; AssignRef 13 at best); h11a no change, 19 forms of the hit counter as an inlined struct method 56-93; esc583 22 -> 14: Credit 0x1994D0 pinned to its declared thiscall in score.drv.cpp (the game's push-victim arg set-up); left: the game stores +0x500 before the +0x68 increment's store and loads +0x80 between them; 17 statement orders: those with the 0x500 store first re-allocate the whole function (51-84), the rest 14-17; permuter 600 s no gain. Older: register roles in the level loop (orig i=EAX lp=EBP tmp=EDX, ours lp=ECX i=EDX tmp=EBP) and the load/store schedule: the game loads [p+0x80] after the [p+0x500] store, ours hoists it above; same shape otherwise; tried: index loop, ++ forms, levels local before/after the 0x500 store, hits0 loaded first, i/lp declaration order, do-while vs while, pointer-end loop, hits through a pointer; suspect: a load/store scheduling difference from the caller context or a struct-typed p; best score 67; esc264: ddc's loop/statement order 67 -> 54, Credit's two flags typed unsigned char (the game's xor ecx,ecx; mov cl,[..] arg loads) 37, byVictim pointer (add eax,esi) 27; left: the 0x500/0x68 store order (game loads +0xC and +0x68, stores +0x500, loads +0x80, inc, stores +0x68; separate hits/increment forms 43-62) and the session/+0xC8 load order after Credit)
// f7a: 11 more forms of the five statements, none better: +0x500 store first with levels before/after the increment
// (61 / 51: the head is then the game's except the +0x68/+0x80 load order, but the Credit argument set-up turns into
// movzx + another push order), post-increment and re-read (61, 68), `hits = old + 1` stored after the levels load
// (78, levels in EBP), AssignRef on the +0x500 or +0x68 store (17, 78, 61), hits through an int pointer (61), levels
// before the +0x4D4 store (14, identical).
// Registers the hit of `p`'s racer on `victim`: marks the contact, advances the level and credits the award.
// victim=EDI, p=ESI. Returns false if the victim was already hit.
bool Func_198E60(CRacer *victim, CRaceProgress *p)
{
    CAwardTracker *tracker = 0;
    if (RacerNoAwards(victim))
        tracker = (CAwardTracker *)((char *)victim + 0x13D8);
    if (!RawAt<bool>(victim, 0x15D6)) {
        RawAt<CRacer *>(victim, 0x15DC) = RawAt<CRacer *>(p, 0xC8);
        RawAt<bool>(victim, 0x15D6) = true;
        RawAt<bool>(victim, 0x15D7) = true;
        // matching (m8r): the time through a reference and the hit count through a volatile read keep the game's order of
        // these loads and stores; the equal arms on `i` below emit nothing but count as one more use of it, which
        // gives i / hits / levels / lp the game's EAX / ECX / EDX / EBP.
        const int &time = RawAt<int>(p, 0xC);
        int now = time;
        int hits = RawAt<MATCH_VOLATILE int>(p, 0x68);
        RawAt<int>(p, 0x500) = now;
        const int *levels = RawAt<const int *>(p, 0x80);
        RawAt<int>(p, 0x68) = ++hits;
        RawAt<CRacer *>(p, 0x4D4) = victim;
        if (levels) {
            int i = 3;
            const int *lp = levels + 3;
            do {
                i--;
                lp--;
                if (hits >= (i ? *lp : *lp)) {
                    int cur = RawAt<int>(p, 0x74);
                    if (i > cur || cur == 4) {
                        RawAt<int>(p, 0x74) = i;
                        break;
                    }
                }
            } while (i != 0);
        }
        unsigned char *byVictim = (unsigned char *)p + RawAt<signed char>(victim, 0x19BC);
        tracker->Credit((CScoreCombo *)((char *)p + 0x124), victim, byVictim[0x4F6], byVictim[0x4F0]);
        SessionScoring()->Hit(victim, RawAt<CRacer *>(p, 0xC8));
        bool *met = &RawAt<bool>(p, 0x5B9 + RawAt<signed char>(victim, 0x19BC));
        if (*met) {
            *met = false;
            RawAt<bool>(victim, 0x168F) = true;
        } else {
            RawAt<bool>(victim, 0x1689 + RawAt<signed char>(RawAt<CRacer *>(p, 0xC8), 0x19BC)) = true;
        }
        if (RawAt<int>(victim, 0x1920) == 1)
            RawAt<float>(victim, 0x240C) = RawAt<float>(victim, 0x10DC) + 5.0f;
        return true;
    }
    return false;
}

// 0x192D70: the finished-race score record of one racer (CB3FinishedScore; placeholder fields).
struct CB3FinishedScore
{
    short id;                   // +0x00
    short id2;                  // +0x02
    int   pad04;
    int   m08;
    float m0c, m10;
    int   m14, m18;
    float best[9];              // +0x1C..0x3C FLT_MAX
    int   m40;
    int   numRacers;            // +0x44
    float m48;
    int   m4c;
    float m50[6];
    int   m68, m6c, m70, m74, m78, m7c, m80, m84, m88, m8c, m90;
    bool  m94, m95;
    short pad96;
    int   m98, m9c;
    bool  ma0, ma1, ma2;
    char  pada3;
    char  pada4[8];
    int   mac[7];

    bool Prepare(short id);
};

// FUNCTION: 0x00192d70 ?Prepare@CB3FinishedScore@@
bool CB3FinishedScore::Prepare(short newId)
{
    CONV_STACK(newId);
    id = newId;
    m08 = 0;
    m0c = 0.0f;
    m10 = 0.0f;
    m18 = 0;
    id2 = -1;
    m14 = -1;
    for (int i = 0; i < 9; i++)
        best[i] = FLT_MAX;
    m40 = -1;
    numRacers = g_raceState.numRacers;
    m48 = -1.0f;
    m4c = 0;
    for (int i = 0; i < 6; i++)
        m50[i] = 0.0f;
    m68 = 0;
    m6c = 0;
    m70 = 4;
    m74 = 4;
    m78 = 4;
    m7c = 0;
    m80 = 0;
    m84 = -1;
    m88 = -1;
    m8c = 0;
    m90 = 0;
    m94 = false;
    m95 = false;
    m98 = 0;
    m9c = 0;
    ma0 = false;
    ma1 = false;
    ma2 = false;
    for (int i = 0; i < 7; i++)
        mac[i] = 0;
    return true;
}

// FUNCTION: 0x00199080
// Per-frame upkeep of a combo: expires the shown award, the combo kinds and the timed marks. this=ECX.
void ScoreComboUpdate(CScoreCombo *c)
{
    CRacer *racer = c->m_racer;
    float t = racer->progress.time;
    if (c->m_awardTime > 0.0f && c->m_awardTime + 0.25f <= t) {
        if (ScoreAwardIsPlain(c->m_award))
            c->m_award = 0;
    }
    if (t >= c->m_f4 + 8.0f)
        c->m_f0 = 0;
    if (c->m_kind != 0 && t >= c->m_d8 + 8.0f)
        c->m_kind = 0;
    if (RawAt<int>(c, 0x114) != 0 && t >= RawAt<float>(c, 0x110)) {
        RawAt<int>(c, 0x114) = 0;
        RawAt<float>(c, 0x110) = -1.0f;
    }
    if (RawAt<int>(c, 0x11C) != 0 && t >= RawAt<float>(c, 0x118)) {
        RawAt<int>(c, 0x11C) = 0;
        RawAt<float>(c, 0x118) = -1.0f;
    }
    if (RawAt<int>(c, 0x124) != 0 && t >= RawAt<float>(c, 0x120)) {
        RawAt<int>(c, 0x124) = 0;
        RawAt<float>(c, 0x120) = -1.0f;
    }
    float left = RawAt<float>(c, 0x144);
    if (left != -1.0f) {
        left -= g_frameTime;
        RawAt<float>(c, 0x144) = left;
        if (left <= 0.0f) {
            RawAt<float>(c, 0x144) = 0.0f;
            if (!RacerNoAwards(racer))
                ScoreComboExpire(c);
        }
    }
}

// FUNCTION: 0x001991B0
// The tail-call target of ScoreComboUpdate: the timed award ran out, so (unless a higher award is showing) post
// the message held in +0x140 with value 0 and mask -1, then arm +0x140 = 0xD1 and the +0x144 timer to -1. this=EAX.
void ScoreComboExpire(CScoreCombo *c)
{
    if (c->m_award <= 0x93) {
        int msg = RawAt<int>(c, 0x140);
        c->Post(msg, 0, -1, false);
        RawAt<int>(c, 0x140) = 0xD1;
        RawAt<float>(c, 0x144) = -1.0f;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00199ab0
// Posts the crash-escape award for slot `idx`: tier by the slot's timer, then by its kind. combo=EAX, idx=ECX.
void ScoreCrashEscapeAward(CScoreCombo *combo, int idx)
{
    CRacer *racer = combo->m_racer;
    int msg = 0x27;
    int pts = 0x19;
    if ((*(float *)((char *)racer + 0x1570 + idx * 4)) <= 15.0f) {
        if ((*(float *)((char *)racer + 0x1570 + idx * 4)) <= 5.0f) {
            msg = 0x29;
            pts = 0x64;
        } else {
            msg = 0x28;
            pts = 0x32;
        }
    }
    if ((*(float *)((char *)racer + 0x1558 + idx * 4)) != -1.0f) {
        switch ((*(int *)((char *)racer + 0x1540 + idx * 4))) {
        case 1: msg = 0x2B; break;
        case 2: msg = 0x2C; break;
        case 3: msg = 0x2D; break;
        case 4: msg = 0x2E; break;
        case 5: msg = 0x2F; break;
        case 7: msg = 0x30; break;
        case 8: msg = 0x31; break;
        case 9: msg = 0x32; break;
        case 11: msg = 0x33; break;
        case 12: msg = 0x2A; break;
        }
    }
    if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1) {
        int n = (int)(float)pts;
        int *pa = (int *)((char *)racer + 0x111C);
        *pa += n;
        int *pb = (int *)((char *)racer + 0x1180);
        *pb += n;
    }
    combo->Post(msg, pts, 1, false);
}
#pragma inline_depth()

// ---- p131_score ----
#include "core/vec4.h"
#include "fx/fxtypes.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modes007.h"

extern float g_takedownWindow;                  // 0x003F7400 (1.0)
extern float g_comboBoostRate;                  // 0x003F75CC (15.0)
extern int   g_comboValues[];                   // 0x003F74D8
extern float g_parallelAngle;                   // 0x0041A798 (25.0)
// 0x0019A050 (score_006; not decompiled): five stack arguments, ret 0x14.
void __stdcall ScoreComboStep(CScoreCombo *combo, int a, CRacer *victim, int value, int event);

// The game-mode object at g_session+0x1B8 as the replay-link code sees it (slots 37 and 40).
class ISessionReplay
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36();
    virtual int  ReplayType();                  // slot 37 (+0x94)
    virtual void V38();
    virtual bool IsLinked();                    // slot 39 (+0x9C)
    virtual bool IsReplayLike();                // slot 40 (+0xA0)
};
static inline ISessionReplay *SessionReplay() { return RawAt<ISessionReplay *>(g_session, 0x1B8); }

// The racer that touched `q`'s racer within the last second (null if none).
static __forceinline CRacer *RecentContact(CRaceProgress *q)
{
    CRacer *r;
    if (RawAt<float>(q, 0x5F0) == -1.0f)
        r = 0;
    else if (q->time > RawAt<float>(q, 0x5F0) + 1.0f)
        r = 0;
    else
        r = RawAt<CRacer *>(q, 0x5EC);
    return r;
}

// The race time is within a second of the mark at racer+off (a negative mark = unset).
static __forceinline bool MarkWithin(CRaceProgress *q, int off)
{
    return (RawAt<float>(RacerOf(q), off) < 0.0f || RawAt<float>(RacerOf(q), 0x10DC) > RawAt<float>(RacerOf(q), off) + 1.0f) ? false : true;
}

// The world's racer slots seen as a member whose inner offset (+0x4D8) equals the takedown times' offset in
// CRaceProgress. VC reduces the slot address onto the times pointer only when the two constants agree (h16a).
struct CWorldRaceBlock4D8
{
    char    pad000[0x4D8];
    CRacer *racers[kMaxRacers];         // +0x4D8 (0x73A1A8)
};
struct CWorldRaceView4D8
{
    char               pad00000[0x12B2D0];
    CWorldRaceBlock4D8 race;            // +0x12B2D0 (0x739CD0)
};

// FUNCTION: 0x00197040 ?CalculateScoreForTakedowns@@YGXPAUCRaceProgress@@@Z
// matching (h16a, 7 -> 0): a plain for loop with a pointer to the current time, and the victim read through
// CWorldRaceView4D8 (h3e's rule from 0x194A80). Either change alone stays at 7 or worse.
// Older notes (formerly not matching: esc658: the game's `mov ecx,(racers-0x4D8); lea eax,[ebp+0x4D8]; sub ecx,ebp` means its strength reduction saw the walker's start as the TREE p+0x4D8 (so the constant folds into the racers address), ours sees the `times` register; but with no `times` variable (a `#define times ((float *)((char *)p + 0x4D8))`, 74; an in-loop `float *fp = &..[i]` in the do / a for loop, 67; unguarded do 96) VC still walks the times and reads the victim as `[ebx*4+racers]`, with or without a `CRacer **racers` local in the guard / at the top / const / raw (67, in the loop 74), and the window add / 0x18FA test change shape; a `float (&times)[6]` reference or `float *const times` 7; the victim through `&times[i] - times` 83 (as bytes 7; with the macro 33 / 74, through an fp copy 24). esc566: still 7 with times
// from a 0x4D8 overlay member array, `(unsigned)p + 0x4D8`, a `CRacer **racers` local; an explicit int racer offset
// against times (10) or `(racers - 0x4D8) - p` (36); permuter 600 s mix + 480 s own: 7; esc323: still 7 with `(float *)p + 0x4D8/4`, a hoisted `CRacer **racers` local; a 0x4D8 overlay struct 67, *times walker 73; the game's racer offset is (racers - 0x4D8) - p, ours racers - (p + 0x4D8): IV factoring tie; esc252 27 -> 7 (ddc's form): guarded do-while (`if (i < n) { times = ..; do .. while (++i < n); }`, times declared inside the guard: outside it 27) and the chained `a = b = false` flag clear; left: `sub ecx,ebp` (racers - 0x4D8 - p) where ours subtracts the times walker; esc114: 37 -> 31 with `times[i]` / `racers[i]` indexed off a loop-invariant `times` (the game then derives the racer address from the time walker, `racers - 0x4D8 - p`); left: the game forms that difference against p (`sub ecx,ebp`) after the jle and loads numRacers into EAX before the pushes, ours against times (`sub ecx,eax`) before the jle; victim kind lands in ECX not EAX; tried: >= 0 form, char/bool/RacerNoAwards forms, stamp as local, pointer-walk fp/rp (37), lim local, !(lim>time); esc114: raw `p + 0x4D8 + i*4` / float-index / cast forms (70-77, everything indexed off EBX), an `n` local (78); esc223: 31 -> 27: the game re-tests the victim's kind after the first arm's `me` test fails (`jne` to `cmp ecx,2`), so the net-flag block is `if (victim kind 0 && me kind 2) A; else if (victim kind 2 && me kind 0) B;` (kind now in ECX like the game) with no `stamp` local (`*fp + window`; with the local the add operands flip); left: the entry (numRacers into EAX before the pushes, racer offset formed against p); a member-array overlay / raw index of the times is 67; hk6_02: outer `if (numRacers > 0)` guard 84, victim fetched before the timer test 62, `int n` bound local 83; esc278 (on the score-7 form): times as `(float *)p + 0x136` (7), times declared inside the do (93), a `CRacer **racers` local before/after times (7), victim through an explicit `&times[i] - p - 0x4D8` byte offset (83); best score 7)
// f3a (13 forms, none kept): the loop in a __forceinline helper taking `times` as a parameter 27, `times` from an
// inline getter 7 (per use 74), a per-entry helper taking `float *` / `float &` 67; a source walker `float *t`
// stepped with i (do / for / while, 8 forms) 67-88: the victim is then read as [ebx*4 + racers], so the game's
// walker is VC's own strength reduction of times[i], not a source pointer.
// Pays out the takedowns whose window has closed (or that were confirmed) against every racer.
void __stdcall CalculateScoreForTakedowns(CRaceProgress *p)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        float *t = &RawAt<float>(p, 0x4D8 + i * 4);
        if (*t >= 0.0f) {
            if (p->time >= *t + g_takedownWindow || RawAt<bool>(p, 0x4F0 + i)) {
                if (!RawAt<bool>(RacerOf(p), 0x18FA) || RawAt<bool>(p, 0x4F0 + i)) {
                    CRacer *victim = ((CWorldRaceView4D8 *)&g_world)->race.racers[i];
                    if (Func_198E60(victim, p)) {
                        if (victim->progress.kind == 0 && ((CRacer *)RacerOf(p))->progress.kind == 2)
                            NetFlag01_A(&g_netSession, RawAt<signed char>(RacerOf(p), 0x19BC));
                        else if (victim->progress.kind == 2 && ((CRacer *)RacerOf(p))->progress.kind == 0)
                            NetFlag01_B(&g_netSession, RawAt<signed char>(victim, 0x19BC));
                    }
                }
                *t = -1.0f;
                RawAt<bool>(p, 0x4F6 + i) = RawAt<bool>(p, 0x4F0 + i) = false;
            }
        }
    }
    CRacer *last = RawAt<CRacer *>(p, 0x4D4);
    if (last && !RacerNoAwards(last))
        RawAt<CRacer *>(p, 0x4D4) = 0;
}

// FUNCTION: 0x00197260 Func_197260
// The g_frameTime-first load order of the boost product needs the M5 volatile read (as FxTrackAir 0x17B980).
// Per-frame step of the near-miss streak: feeds the threshold tracker and the boost bar, pays
// the streak out when it is over. progress=EAX.
void Func_197260(CRaceProgress *p)
{
    if (RawAt<bool>(p, 0x5E4)) {
        float t = g_frameTime + RawAt<float>(p, 0x5C4);
        CThresholdTracker *streak = (CThresholdTracker *)((char *)p + 0x5C4);
        ThresholdUpdate(streak, t);
        p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_comboBoostRate);
        RawAt<bool>(p, 0x5E4) = false;
        RawAt<bool>(p, 0x5D4) = true;
        CRacer *v = RawAt<CRacer *>(p, 0x5E0);
        if (v && !RacerNoAwards(v) && v->progress.kind == 1
            && RawAt<signed char>(p, 0x5D5) == RawAt<signed char>(p, 0x5D7) - 1
            && streak->value >= 1.0f) {
            CRacer *self = RawAt<CRacer *>(p, 0xC8);
            CVec4 diff;
            diff.v = _mm_sub_ps(*(__m128 *)((char *)self + 0x40), *(__m128 *)((char *)v + 0x40));
            CSlotCar *car = g_slotCars[RawAt<signed char>(v, 0x19BC)].car;
            if (0.0f > diff.Dot(*(CVec4 *)((char *)self + 0x10)))
                car->Func_125100(4, 0.25f, RawAt<char *>(car, 0x204) + 0x10);
            else
                car->Func_125100(8, 0.25f, RawAt<char *>(car, 0x204) + 0x10);
            CrashStartCall(g_64ACE8, car, RawAt<signed char>(RawAt<CRacer *>(p, 0x5E0), 0x19BC), 0, 0);
        }
    } else if (RawAt<bool>(p, 0x5D4)) {
        int s = RawAt<signed char>(p, 0x5D5);
        if (s != -1)
            ScoreComboStep((CScoreCombo *)((char *)p + 0x124), 1, RawAt<CRacer *>(p, 0x5E0), g_comboValues[s], s);
        RawAt<int>(p, 0x5CC) = RawAt<int>(p, 0x5C4);
        RawAt<char>(p, 0x5D6) = RawAt<char>(p, 0x5D5);
        RawAt<int>(p, 0x5C8) = RawAt<int>(RawAt<void *>(p, 0x5DC), 0xC);
        RawAt<float>(p, 0x5C4) = 0.0f;
        RawAt<bool>(p, 0x5D4) = false;
        RawAt<signed char>(p, 0x5D5) = -1;
    }
}

// FUNCTION: 0x00197be0 Func_197BE0
// Two racers hit each other: registers the slam unless one just got hit by the other's
// opponent, and flags it for the network. flag=AL, a=ECX, b=EDI, d on the stack.
bool Func_197BE0(CCarEntity *a, bool flag, CCarEntity *b, int d)
{
    CRacer *oppB = ((CRacer *)b)->progress.opponent;
    CRacer *oppA = ((CRacer *)a)->progress.opponent;
    if (oppA->progress.state == 3 || oppB->progress.state == 3)
        return false;
    CRacer *contactA = RecentContact(&oppA->progress);
    CRacer *contactB = RecentContact(&oppB->progress);
    if (contactB == oppA || contactA == oppB)
        return false;
    SlamImpl((CSlotCar *)a, (CSlotCar *)b, d, flag);
    CRacer *ra = ((CRacer *)a)->progress.opponent;
    if (ra->progress.kind == 2) {
        if (((CRacer *)b)->progress.opponent->progress.kind == 0) {
            NetFlagSet_A(&g_netSession, ra->progress.slot, flag);
            return true;
        }
    }
    if (ra->progress.kind == 0) {
        CRacer *rb = ((CRacer *)b)->progress.opponent;
        if (rb->progress.kind == 2)
            NetFlagSet_B(&g_netSession, rb->progress.slot, flag);
    }
    return true;
}

// FUNCTION: 0x00197d20 Func_197D20
// Two racers trade paint: registers it unless the contact marks say it was already counted,
// and flags it for the network. a=EAX, b=EBX, two stack arguments.
bool Func_197D20(CCarEntity *a, CCarEntity *b, int d, bool flag)
{
    CRaceProgress *q = &((CRacer *)b)->progress.opponent->progress;
    CRacer *oppA = ((CRacer *)a)->progress.opponent;
    if (oppA->progress.state == 3 || q->state == 3)
        return false;
    if (RecentContact(q) == oppA) {
        if (MarkWithin(&oppA->progress, 0x1690))
            return false;
        if (q->TimeSinceMarkB(1.0f))
            return false;
    }
    if (MarkWithin(&oppA->progress, 0x158C))
        return false;
    if (q->TimeSinceMarkA(1.0f))
        return false;
    TradingPaintImpl((CSlotCar *)a, (CSlotCar *)b, MeetArg(d), MeetFlag(flag));
    CRacer *ra = ((CRacer *)a)->progress.opponent;
    if (ra->progress.kind == 2) {
        if (((CRacer *)b)->progress.opponent->progress.kind == 0) {
            NetFlag08_A(&g_netSession, ra->progress.slot);
            return true;
        }
    }
    if (ra->progress.kind == 0) {
        CRacer *rb = ((CRacer *)b)->progress.opponent;
        if (rb->progress.kind == 2)
            NetFlag08_B(&g_netSession, rb->progress.slot);
    }
    return true;
}

// Func_197F90's third argument: the body never reads it, yet both game callers push it (push / add esp,4).
// LTCG drops an unread scalar parameter but keeps an unread aggregate passed by value, so it is a one-int POD
// struct (no constructor: a converting constructor builds it in the argument slot instead of a push). esc384.
// SMeetArg is declared in score/scoreprogress.h (esc688: TradingPaintImpl takes it and SMeetFlag by value too).

// The orientation matrix (four CVec4 rows, position in row 3) of a car.
static __forceinline CVec4 *CarMatrix(CCarEntity *car) { return RawAt<CVec4 *>(car, 0x204); }

// FUNCTION: 0x00197f90 Func_197F90
// How two cars meet, from their orientation matrices: 1 = head-on and close (plays the cue),
// 2/3 = side on, running opposite/parallel, 0 = neither. a=EAX, b=ECX (declared (b, a): the build gives
// the first declared scratch parameter ECX).
int Func_197F90(CCarEntity *b, CCarEntity *a, SMeetArg arg)
{
    float ang = AngleBetween(&CarMatrix(b)[2], &CarMatrix(a)[2]);
    if (45.0f > ang) {
        CVec4 diff;
        diff.v = _mm_sub_ps(CarMatrix(a)[3].v, CarMatrix(b)[3].v);
        if (g_k3A7964 > AngleBetween(&diff, &CarMatrix(b)[2])) {
            g_sfx.Func_141700(a, b);
            return 1;
        }
    } else if (135.0f > ang) {
        CVec4 *ma = CarMatrix(a);
        CVec4 *mb = CarMatrix(b);
        CVec4 diff;
        diff.v = _mm_sub_ps(mb[3].v, ma[3].v);
        diff.Normalise();
        float d1 = mb[0].Dot(ma[2]);
        float d2 = diff.Dot(ma[0]);
        float deg = (PI / 2 - ATan2(d1, Sqrt(1.0f - d1 * d1))) * RAD_TO_DEG;
        if (g_parallelAngle > deg || deg > 180.0f - g_parallelAngle) {
            MATCH_VOLATILE union { float f;   // MATCH_VOLATILE: the sign-bit round trip through memory; plain loses MATCH 0x197F90
 unsigned int u; } s;
            s.f = d2;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float sign2 = s.f;
            s.f = d1;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float sign1 = s.f;
            if (sign2 == sign1)
                return 3;
            return 2;
        }
    }
    return 0;
}

// FUNCTION: 0x00198250 ?Func_198250@CRacerEndBlock@@QAE_N_NPAUCRacer@@@Z
// Swaps the end-of-race block of the two racers when the session links replays; this=EDI.
bool CRacerEndBlock::Func_198250(bool force, CRacer *racer)
{
    if (!SessionReplay()->IsReplayLike())
        return false;
    CRacerEndBlock *other = (CRacerEndBlock *)((char *)g_raceState.racers[racer->progress.slot == 0] + 0x16D0);
    if (SessionReplay()->ReplayType() != 4 || force || RawAt < char > (SessionReplay(), 0x73)) {
        if (other->f08) {
            if (f95 || other->f95) {
                int t = f84;
                f84 = other->f84;
                other->f84 = t;
                t = f90;
                f90 = other->f90;
                other->f90 = t;
                unsigned long c = f94;
                f94 = other->f94;
                other->f94 = c;
                t = f8c;
                f8c = other->f8c;
                other->f8c = t;
                t = f98;
                f98 = other->f98;
                other->f98 = t;
                bool c2 = f95;
                f95 = other->f95;
                other->f95 = c2;
                RawAt < bool > (SessionReplay(), 6) = true;
                return true;
            }
        }
    }
    return false;
}

// Crash Breaker kind -> scoring mode (the game expands this at three sites).
static __forceinline void SetBreakerMode(CRacerEndBlock *e, int kind)
{
    switch (kind) {
    default:
        e->f8c = 1;
        break;
    case 6:
        e->f8c = 4;
        break;
    case 5:
        e->f8c = 2;
        break;
    case 4:
        e->f8c = -2;
        break;
    }
}

// BreakerKind with an empty partner (expanded in the single-racer path).
static __forceinline int SoloBreakerKind(unsigned char a)
{
    if (a & 1)
        return 4;
    if (((C_vt_003B122C *)&g_breakerState)->m_4fa)
        return 9;
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

// BreakerScale expanded (single-racer path).
static __forceinline int ScaleInline(int a, int mode, int b)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// FUNCTION: 0x00198390 ?ProgressReplayHook@@YAXPAUCRaceProgress@@@Z
// esc102: matched once BreakerKind was declared (state, a, b) and BreakerScale (b, a, mode) (register
// arguments are set up in reverse declaration order; sv59_03 found the sites) and the linked arm's
// g_fe_5A3759 test jumps to the shared tail (`if (g_fe) goto done; goto swap;`: game jne done / jmp swap).
// Fills the Crash Breaker part of the end-of-race block (shares, award total, flags, scale) of this
// progress object and, in a linked session, of the other racer's, then swaps via Func_198250.
// progress=EAX (EDI inside).
void ProgressReplayHook(CRaceProgress *p)
{
    CRacerEndBlock *e = (CRacerEndBlock *)p;
    CRacer *car = RawAt<CRacer *>(p, 0xC8);
    int slot = car->progress.slot;
    C_vt_003B122C *bs = (C_vt_003B122C *)&g_breakerState;
    if (car->progress.kind != 2) {
        e->f95 = bs->m_4fb;
        CBreakerState *st = &g_breakerState;
        e->f84 = BreakerSlotShare(st, slot);
        e->f90 = st->AwardTotal(slot);
        unsigned char f = 0;
        if (bs->m_flags3[slot][0])
            f = 1;
        if (bs->m_flags3[slot][1])
            f |= 2;
        if (bs->m_flags3[slot][2])
            f |= 4;
        if (bs->m_4fb)
            f |= 8;
        e->f94 = f;
    }
    if (g_session && RawAt<ISessionReplay *>(g_session, 0x1B8) && SessionReplay()->IsLinked()) {
        CRacer *oc = g_raceState.racers[slot == 0];
        CRacerEndBlock *o = (CRacerEndBlock *)((char *)oc + 0x16D0);
        if (o->f08 != 0) {
            SetBreakerMode(e, BreakerKind(&g_breakerState, e->f94, o->f94));
            e->f98 = BreakerScale(e->f84, e->f90, e->f8c);
            SetBreakerMode(o, BreakerKind(&g_breakerState, o->f94, e->f94));
            o->f98 = BreakerScale(o->f84, o->f90, o->f8c);
            if (g_fe_5A3759)
                goto done;
            goto swap;
        } else {
            e->f8c = 0;
            e->f98 = 0;
        }
    } else {
        SetBreakerMode(e, SoloBreakerKind(e->f94));
        e->f98 = ScaleInline(e->f90, e->f8c, e->f84);
        if (!g_fe_5A3759 && (SessionReplay()->IsLinked() || SessionReplay()->IsReplayLike())) {
        swap:
            e->Func_198250(false, RawAt<CRacer *>(p, 0xC8));
        }
    }
done:
    e->pad88 = BreakerPlayedCount(&g_breakerState, RawAt<CRacer *>(p, 0xC8)->progress.slot);
}

extern float g_oncomingMinSpeed;               // 0x003F73A8 (30.0)
extern float g_oncomingMinTime;                // 0x003F73AC (10.0)
extern float g_oncomingBoostRate;              // 0x003F73B0 (0.3)
extern float g_driftMinSpeed;                  // 0x003F73B4 (30.0)
extern float g_driftMinTime;                   // 0x003F73B8 (10.0)
extern float g_driftBoostRate;                 // 0x003F73BC (1.0)
extern int   g_oncomingAwards[];               // 0x003F74A0 (indexed by level; 100...)
extern int   g_driftAwards[];                  // 0x003F74B0

// RawAt is an out-of-line call under inline_depth(0): use a macro here.
#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))
#pragma inline_depth(0)

// FUNCTION: 0x00196be0 ?CalculateScoreForOncoming@@YAXPAUCRaceProgress@@M@Z
// (the [134] store goes through its own pointer local so the level load stays below it, as in the
// game; the qualifying flag is an int 1/0, `mov eax,1 / xor eax,eax`)
// Per-frame Oncoming tracking: while the car qualifies the tracker accumulates and feeds the boost
// bar; when it ends the pending award is paid out (points when the mode scores, and a message).
// progress=EDI, dt=XMM1.
void CalculateScoreForOncoming(CRaceProgress *p, float dt)
{
    CRacer *car = RAWF(CRacer *, p, 0xC8);
    RAWF(bool, p, 0x384) = (RAWF(bool, car, 0x18fc) && RAWF(float, car, 0x64) * g_k38994C >= g_oncomingMinSpeed) ? 1 : 0;
    if (RAWF(bool, p, 0x384)) {
        float *tr = &RAWF(float, p, 0x374);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_oncomingMinTime) {
            if (RAWF(bool, p, 0x3c9))
                p->boostBar.Add(g_oncomingBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_oncomingBoostRate);
            RAWF(bool, p, 0x3c9) = true;
        }
        return;
    }
    if (RAWF(bool, p, 0x3c9)) {
        if (RAWF(signed char, p, 0x385) >= 0) {
            int pts = g_oncomingAwards[RAWF(signed char, p, 0x385)];
            if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1) {
                int n = (int)(float)pts;
                int *pa = (int *)((char *)p + 0x4C);
                *pa += n;
                int *pb = (int *)((char *)p + 0xB8);
                *pb += n;
            }
            pts = g_oncomingAwards[RAWF(signed char, p, 0x385)];
            if (!g_game.IsShowingReplay()) {
                if (RAWF(int, p, 0x254) > 0x73) {
                    if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1)
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                } else {
                    RAWF(bool, p, 0x135) = false;
                    if (!RAWF(bool, RAWF(CRacer *, p, 0x26C), 0x18FA)) {
                        if (!((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1))
                            pts = 0;
                        RAWF(int, p, 0x254) = 0x73;
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                        RAWF(int, p, 0x25C) = RAWF(int, RAWF(CRacer *, p, 0x26C), 0x10DC);
                        bool *posted = (bool *)((char *)p + 0x134);
                        *posted = true;
                        RAWF(int, p, 0x260) = (int)*(signed char *)((char *)p + 0x385);
                    }
                }
            }
        }
        RAWF(float, p, 0x58) += RAWF(float, p, 0x374);
        if (RAWF(float, p, 0x374) > RAWF(float, p, 0x5c))
            RAWF(float, p, 0x5c) = RAWF(float, p, 0x374);
    }
    RAWF(float, p, 0x374 + 8) = RAWF(float, p, 0x374);
    RAWF(char, p, 0x385 + 1) = RAWF(char, p, 0x385);
    RAWF(int, p, 0x374 + 4) = RAWF(int, RAWF(void *, p, 0x38c), 0xC);
    RAWF(float, p, 0x374) = 0.0f;
    RAWF(bool, p, 0x384) = false;
    RAWF(signed char, p, 0x385) = -1;
    RAWF(bool, p, 0x3c9) = false;
}

// FUNCTION: 0x00196e10 ?CalculateScoreForDrift@@YAXPAUCRaceProgress@@M@Z (as Oncoming: [134] through a pointer local, int 1/0 flag)
// Per-frame Drift tracking: while the car qualifies the tracker accumulates and feeds the boost
// bar; when it ends the pending award is paid out (points when the mode scores, and a message).
// progress=EDI, dt=XMM1.
void CalculateScoreForDrift(CRaceProgress *p, float dt)
{
    CRacer *car = RAWF(CRacer *, p, 0xC8);
    RAWF(bool, p, 0x3a0) = (RAWF(bool, car, 0x10c2) && RAWF(float, car, 0x64) * g_k38994C >= g_driftMinSpeed) ? 1 : 0;
    if (RAWF(bool, p, 0x3a0)) {
        float *tr = &RAWF(float, p, 0x390);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_driftMinTime) {
            if (RAWF(bool, p, 0x3ca))
                p->boostBar.Add(g_driftBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_driftBoostRate);
            RAWF(bool, p, 0x3ca) = true;
        }
        return;
    }
    if (RAWF(bool, p, 0x3ca)) {
        if (RAWF(signed char, p, 0x3a1) >= 0) {
            int pts = g_driftAwards[RAWF(signed char, p, 0x3a1)];
            if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1) {
                int n = (int)(float)pts;
                int *pa = (int *)((char *)p + 0x4C);
                *pa += n;
                int *pb = (int *)((char *)p + 0xB8);
                *pb += n;
            }
            pts = g_driftAwards[RAWF(signed char, p, 0x3a1)];
            if (!g_game.IsShowingReplay()) {
                if (RAWF(int, p, 0x254) > 0x71) {
                    if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1)
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                } else {
                    RAWF(bool, p, 0x135) = false;
                    if (!RAWF(bool, RAWF(CRacer *, p, 0x26C), 0x18FA)) {
                        if (!((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1))
                            pts = 0;
                        RAWF(int, p, 0x254) = 0x71;
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                        RAWF(int, p, 0x25C) = RAWF(int, RAWF(CRacer *, p, 0x26C), 0x10DC);
                        bool *posted = (bool *)((char *)p + 0x134);
                        *posted = true;
                        RAWF(int, p, 0x260) = (int)*(signed char *)((char *)p + 0x3a1);
                    }
                }
            }
        }
        RAWF(float, p, 0x60) += RAWF(float, p, 0x390);
        if (RAWF(float, p, 0x390) > RAWF(float, p, 0x64))
            RAWF(float, p, 0x64) = RAWF(float, p, 0x390);
    }
    RAWF(float, p, 0x390 + 8) = RAWF(float, p, 0x390);
    RAWF(char, p, 0x3a1 + 1) = RAWF(char, p, 0x3a1);
    RAWF(int, p, 0x390 + 4) = RAWF(int, RAWF(void *, p, 0x3a8), 0xC);
    RAWF(float, p, 0x390) = 0.0f;
    RAWF(bool, p, 0x3a0) = false;
    RAWF(signed char, p, 0x3a1) = -1;
    RAWF(bool, p, 0x3ca) = false;
}

extern float g_score3F73A0;        // 0x003F73A0 (5.0) air: tracker value before boost is paid
extern float g_score3F73A4;        // 0x003F73A4 (2.0) air: boost per unit
extern int   g_score3F7490[];      // 0x003F7490 (100, 250, 500, 1000) air award points by level
extern int   g_rumbleAirBigAirJoltType0Samll1Large;       // 0x004A1CA8
extern float g_rumbleAirBigAirFadeTimeS;                  // 0x004A1CAC
extern float g_rumbleAirBigAirBaseJoltAmount00To10;       // 0x003C8454
extern float g_rumbleAirBigAirJoltTimeS;                  // 0x003C8458

// FUNCTION: 0x00196940 ?CalculateScoreForAir@@YAXPAUCRaceProgress@@M@Z
// (match_m20: the landing add `[50] += [358]` loads [50] first only when [358] is read through a second
// pointer variable (a copy of p); with one base both operand orders load [358] first.)
// Per-frame air tracking, like CalculateScoreForOncoming: while the racer is airborne (+0x10C0) the
// tracker +0x358 accumulates and, past g_score3F73A0, feeds the boost bar; on landing the level's
// points are paid (message 0x72) and a human player's pad gets the big-air jolt.
// progress=EDI, dt=XMM1.
void CalculateScoreForAir(CRaceProgress *p, float dt)
{
    RAWF(bool, p, 0x368) = RAWF(bool, RAWF(CRacer *, p, 0xC8), 0x10C0);
    if (RAWF(bool, p, 0x368)) {
        float *tr = &RAWF(float, p, 0x358);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_score3F73A0) {
            if (RAWF(bool, p, 0x3c8))
                p->boostBar.Add(g_score3F73A4 * dt);
            else
                p->boostBar.Add(t->value * g_score3F73A4);
            RAWF(bool, p, 0x3c8) = true;
        }
        return;
    }
    if (RAWF(bool, p, 0x3c8)) {
        if (RAWF(signed char, p, 0x369) >= 0) {
            int pts = g_score3F7490[RAWF(signed char, p, 0x369)];
            if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1) {
                int n = (int)(float)pts;
                int *pa = (int *)((char *)p + 0x4C);
                *pa += n;
                int *pb = (int *)((char *)p + 0xB8);
                *pb += n;
            }
            pts = g_score3F7490[RAWF(signed char, p, 0x369)];
            if (!g_game.IsShowingReplay()) {
                if (RAWF(int, p, 0x254) > 0x72) {
                    if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1)
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                } else {
                    RAWF(bool, p, 0x135) = false;
                    if (!RAWF(bool, RAWF(CRacer *, p, 0x26C), 0x18FA)) {
                        if (!((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1))
                            pts = 0;
                        RAWF(int, p, 0x254) = 0x72;
                        RAWF(int, p, 0x258) = Max(pts, RAWF(int, p, 0x258));
                        RAWF(int, p, 0x25C) = RAWF(int, RAWF(CRacer *, p, 0x26C), 0x10DC);
                        bool *posted = (bool *)((char *)p + 0x134);
                        *posted = true;
                        RAWF(int, p, 0x260) = (int)*(signed char *)((char *)p + 0x369);
                    }
                }
            }
        }
        CRaceProgress *air = p;         // the tracker read through a second pointer: the add loads [50] first
        RAWF(float, p, 0x50) += RAWF(float, air, 0x358);
        RAWF(int, p, 0x354)++;
        if (RAWF(float, p, 0x358) > RAWF(float, p, 0x54))
            RAWF(float, p, 0x54) = RAWF(float, p, 0x358);
        CRacer *car = RAWF(CRacer *, p, 0xC8);
        if (RAWF(int, car, 0x1920) == 0 && RAWF(signed char, p, 0x369) >= 0
            && RAWF(float, RAWF(char *, car, 0x2440), 0xBC) * g_k38994C > g_k3A7950)
            g_game.input.Jolt(g_rumbleAirBigAirJoltType0Samll1Large, RAWF(char, car, 0x27D0),
                              g_rumbleAirBigAirBaseJoltAmount00To10,
                              RAWF(signed char, p, 0x369) * g_rumbleAirBigAirJoltTimeS, 0.0f,
                              g_rumbleAirBigAirFadeTimeS, 0xFFFF);
    }
    RAWF(float, p, 0x358 + 8) = RAWF(float, p, 0x358);
    RAWF(char, p, 0x369 + 1) = RAWF(char, p, 0x369);
    RAWF(int, p, 0x358 + 4) = RAWF(int, RAWF(void *, p, 0x370), 0xC);
    RAWF(float, p, 0x358) = 0.0f;
    RAWF(bool, p, 0x368) = false;
    RAWF(signed char, p, 0x369) = -1;
    RAWF(bool, p, 0x3c8) = false;
}
#pragma inline_depth()
#undef RAWF

extern float g_tradeBoost;                     // 0x003F742C (3.0)
extern int   g_tradePoints;                    // 0x003F7438 (25)
extern int   g_tradePointsBonus;               // 0x003F7444 (15)

// FUNCTION: 0x001987a0 (m1b MATCH, 26 -> 0: kind stored and points read back through volatile, instead of CONV_EXPOSE(points);
// g_tradePoints and rb read first. History: k1a unchanged, 28 forms of an inlined award step without the exposed points (parameter
// orders, kind chosen inside / outside, points by reference): 44-84; i3a unchanged, 182 generated forms; h9a: no one-step edit helps; h6a 31 -> 26: rb and combo before points, the bonus as a ternary assignment (~120 forms;
// rb exposed 67, kind exposed 33-38, the ternary as the argument 36). h3e no change at 31, 10 forms: a separate `total` local 55 (kind exposed 54), ternary
// total 41, step helper variants 48-92, const-ref parameters 59-61; h1e 37 -> 31: the closing flash tests are `A && B .. else if (C && D)`, not
// nested ifs (the game's failed inner test falls into the second pair, 0x19894C). h1e, no better: kind picked by
// a ternary 49, a value local for the bonus 41-55, a (combo, head, rb, points) helper with one of them exposed
// 58-81; a volatile read keeps rb's load early but VC then spills rb, not points (59-89). f43j 55 -> 37: CONV_EXPOSE(points) (local-exposure sweep): the game keeps
// points at [esp+0x10] (stored at 0x1987F9, reloaded at 0x198811) and kind at [esp+0x14]; with points in memory
// the frame is the game's `sub esp,8` and kind gets its `mov [slot],4 / 3` stores by itself. Left: the game
// loads points (EDX) and rb (ECX) right after Func_197F90, before head is formed, and never stores points back
// after the bonus add (a spill, not a memory variable): ours loads rb at its push and re-stores points. kind
// exposed alone 38, both 42, + combo 50, + boost 53, rb exposed 66-70; declaration / statement orders of
// points / rb / combo / kind no change; a forceinline (combo, kind, rb, points) helper with the bonus test inside
// (arguments right to left = the game's load order) 74-78, with kind / points exposed in it 61-70.
// esc688 62 -> 55 and the game's convention in the whole-program link (a, b, arg,
// flag all pushed): arg and the never-read flag are one-member PODs passed by value (SMeetArg / SMeetFlag,
// score/scoreprogress.h); with `int arg, bool flag` LTCG took arg in EAX and dropped flag, which cost
// RegisterNetworkTradingPaint 0x1976D0 and Func_197D20 0x197D20 their call set-up there. Tried: points/kind as one
// local struct (60: VC splits it). esc594 68 -> 62: CBoostBar::Add's tail through a `CBoostBar *bar = &pa->boostBar`
// pointer (both adds now load the field and add v's register, the whole boost block agrees); left: the game loads rb
// right after Func_197F90 and spills points/kind (sub esp,8), ours keeps points in ECX and puts kind in the arg slot;
// esc592 81 -> 68: the boost fields loaded into a local before `+= v` (the game loads
// the field and adds v's register); the 0x108 add still copies v (tried `v + field`, `t = v; t += field`, `+=`: all keep
// it); esc384 105 -> 81: the 3rd argument push comes back with Func_197F90's param as
// the POD SMeetArg (103), then the combo pointer local (the 0x26C test read as combo+0x148, as the game) and an rb local
// (81). Left: the game spills points and kind (sub esp,8), ours keeps points in ECX and loads rb at its use; tried:
// rb/combo/kind/points declaration orders (81/92/115). Older note: orig pushes the 3rd arg to Func_197F90 (push eax / add esp,4; callee never reads it, ours LTCG-drops it) and keeps kind/points/boost in two stack slots (sub esp,8) with ecx=a, eax=arg; ours has a different register/spill layout throughout; same operations and order; tried: (b,a)->(a,b) call order, kind/points locals, 3rd unused param on Func_197F90)
// Pays out a paint trade between the cars a and b (placeholder names; the progress objects are
// those of the racers each car belongs to): combo award for `a`'s racer, scaled boost and score
// on the first racer, a flash when a human trades with an AI.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg m, SMeetFlag flag)
{
    CRaceProgress *pa = &RawAt<CRacer *>(a, 0x13F4)->progress;
    CRaceProgress *pb = &RawAt<CRacer *>(b, 0x13F4)->progress;
    bool head = Func_197F90((CCarEntity *)a, (CCarEntity *)b, m) == 1;
    int unit = g_tradePoints;
    CRacer *rb = RawAt<CRacer *>(b, 0x13F4);
    char *combo = (char *)pa + 0x124;
    int points = unit;
    // The game spills kind and points around the test. The volatile store of kind and the volatile read of points are the
    // only forms found that keep both in memory (m1b: without the first 77, without the second 42).
    int kind;
    *(MATCH_VOLATILE int *)&kind = 4;
    if (!head)
        kind = 3;
    int total = RawAt<bool>(RawAt<CRacer *>(combo, 0x148), 0x11EE)
        ? *(MATCH_VOLATILE int *)&points + g_tradePointsBonus : points;
    ScoreComboStep((CScoreCombo *)combo, kind, rb, total, 0);
    float boost = g_tradeBoost;
    if (!g_game.IsShowingReplay()) {
        float v = (RawAt<float>(pa, 0x118) + RawAt<float>(pa, 0x114)) * boost;
        if (g_session && RawAt<ISessionScoring *>(g_session, 0x1B8))
            v *= RawAt<ISessionScoring *>(g_session, 0x1B8)->ScoreScale();
        // CBoostBar::Add's tail (0x17A530) through a bar pointer, as the game inlined it (esc594): with raw
        // RawAt<float>(pa, 0x108) offsets VC copied v and added the field from memory (`movaps xmm1,xmm0;
        // addss xmm1,[edi+0x108]`); the member form gives the game's `movss xmm1,[edi+0x108]; addss xmm1,xmm0`
        CBoostBar *bar = &pa->boostBar;
        bar->m_earned += v;
        bar->m_fill += v;
        if (bar->m_fill > bar->m_size)
            bar->m_fill = bar->m_size;
    }
    if (!head)
        pb->boostBar.Add(g_tradeBoost);
    RawAt<float>(pa, 0x5C0) = RawAt<float>(pa, 0xC);
    RawAt<float>(pb, 0x5C0) = RawAt<float>(pb, 0xC);
    RawAt<CRacer *>(pb, 0x5EC) = RawAt<CRacer *>(a, 0x13F4);
    RawAt<float>(pb, 0x5F0) = RawAt<float>(pb, 0xC);
    RawAt<CRacer *>(pa, 0x5EC) = RawAt<CRacer *>(b, 0x13F4);
    RawAt<float>(pa, 0x5F0) = RawAt<float>(pa, 0xC);
    if (!head) {
        CRacer *ra = RawAt<CRacer *>(a, 0x13F4);
        if (ra->progress.kind == 0 && RawAt<CRacer *>(b, 0x13F4)->progress.kind == 1)
            ((CAIBehaviour *)((char *)RawAt<CRacer *>(b, 0x13F4) + 0x1B70))->StartFlash(1);
        else if (ra->progress.kind == 1 && RawAt<CRacer *>(b, 0x13F4)->progress.kind == 0)
            ((CAIBehaviour *)((char *)ra + 0x1B70))->StartFlash(1);
    }
    return true;
}

// ---- 0x1959A0 DetectAndScoreTailgating and its tuning ---------------------------------------------------------
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
extern float g_score3F75B4;        // 0x003F75B4 (15.0) tailgating: maximum distance (m)
extern float g_score3F75BC;        // 0x003F75BC (15.0) tailgating: maximum angle off the car ahead (deg)
extern float g_score3F75C0;        // 0x003F75C0 (15.0) tailgating: boost per second
extern float g_score3F75C4;        // 0x003F75C4 (0.5) tailgating: time behind before boost is paid (s)
extern const unsigned g_flashPatterns[16];             // 0x003A2638
extern int   g_nextFlashPattern;                        // 0x004A1E24

// A per-racer value tracker (CThresholdTracker) closes its sample: the value becomes the previous one.
static __forceinline void ScoreTrackerClose(char *t)
{
    *(int *)(t + 8) = *(int *)t;
    t[0x12] = t[0x11];
    *(int *)(t + 4) = *(int *)(*(char **)(t + 0x18) + 0xC);
    *(float *)t = 0.0f;
    t[0x10] = 0;
    t[0x11] = (char)0xFF;
}

#define TG_(T, off) (*(T *)((char *)p + (off)))

// FUNCTION: 0x001959a0 ?DetectAndScoreTailgating@@ (i7a MATCH, 25 -> 0: a dead test on the old target's pointer, the frame time read first; h12a unchanged, 16 forms; h9a: every one-step edit, 24 with `p + 0x598` in a local, not
// kept; h6a unchanged: ~100 climbed forms of the kind switch and the tracker
// close helper. esc622 53 -> 47: the flash time +0x1BC0 stored before
// the pattern +0x1BC4 (as SlamImpl 0x1989A0 writes them); a slot on +0x1BC4 no effect. History: the game stores a dead `mov dword [esp+0x1c],0` (the dist spill slot) at the head of the target-switch branch, which shifts every later jump; the close sequences then differ only in register names; everything else identical; tried: a `prev` racer local set to 0, award argument order (fixed: ScoreTailgateAward is (combo, tracker)), dist declared in the loop (no change), `dist = 0.0f` re-set inside the switch branch (LTCG deletes it as dead, no change); suspect: the game's dist slot escapes or is read later, which LTCG keeps; best score 53)
// f42c 47 -> 25: that dead store is an INT zero (`mov dword`, not `xorps; movss`) = an address-exposed int local
// of the switch block (`int unusedZero = 0; CONV_EXPOSE(unusedZero);`, it shares the dist spill slot); the same
// local at function scope 40, `dist = 0.0f` in the branch with dist exposed 50, a `const float &` zero argument of
// a forceinline close helper 47 (deleted). Left: EAX/ECX/EDX names in the two inlined ScoreTrackerClose copies
// (game first copy value=EAX flag=CL clock=EDX, second ECX/DL/EAX; ours ECX/DL/EAX and EDX/AL/ECX) and the
// m_5B4 index in EDX before the racer load; permuter 300 s: 23.
// (comparisons written `!(limit >= x)` for the game's `movss xmm1,[limit]; comiss xmm1,x; jb`)
// The nearest other racer ahead (1.5..15 m, faster than 60 mph, within 15 deg of its heading). Staying behind
// the same one for 0.5 s pays boost dt*15 a frame (CBoostBar::Add); an AI tailgater flashes its lights (the
// inlined CAIBehaviour::StartFlash), a player marks the car ahead (+0x1688). Switching targets (0.3 s after the
// last switch) pays the tailgate award (0x199460) and restarts the tracker +0x598.
void DetectAndScoreTailgating(CRaceProgress *p)
{
    int best = -1;
    float bestDist = g_score3F75B4;
    bool found = false;
    float dist = 0.0f;
    for (int i = 0; i < g_scoreRacerCount73A19C; i++) {
        char *other = ((char **)g_racerSlots73A1A8)[i];
        char *me = TG_(char *, 0xC8);
        if (other == me)
            continue;
        char *obj = *(char **)(g_racerSlotObjs64B38C + i * 0x30);
        if (60.0f > *(float *)(obj + 0xBC) * g_k38994C)
            continue;
        CVec4 d;
        d.v = _mm_sub_ps(((CVec4 *)(other + 0x40))->v, ((CVec4 *)(me + 0x40))->v);
        dist = d.NormaliseLength();
        if (!(bestDist >= dist) || !(dist > 1.5f))
            continue;
        if (!(g_score3F75BC >= AngleBetween((CVec4 *)(other + 0x30), &d)))
            continue;
        best = i;
        bestDist = dist;
        found = true;
    }
    int cur = TG_(int, 0x5B4);
    if (cur != best) {
        if (p->time > TG_(float, 0x59C) + 0.3f) {
            // f42c (47 -> 25): the game stores an int 0 into the dist spill slot here and never reads it
            // (`mov dword [esp+0x1c],0` between `cmp cur,-1` and its je): an address-exposed int local of
            // this block (a block-scoped exposed local shares a spill slot; at function scope 40, as a
            // float `dist = 0` with dist exposed 50: `xorps; movss`).
            int unusedZero = 0;
            CONV_EXPOSE(unusedZero);
            if (cur != -1) {
                // i7a: the dead test (same value, no instruction left) lets the pointer take EAX; the scratch registers
                // of the whole function follow it (25 -> 0).
                char *was = ((char **)g_racerSlots73A1A8)[cur] ? ((char **)g_racerSlots73A1A8)[cur] : 0;
                was[0x1688] = 0;
            }
            if (TG_(bool, 0x5A8))
                ScoreTailgateAward((CScoreCombo *)((char *)p + 0x124), (char *)p + 0x598);
            ScoreTrackerClose((char *)p + 0x598);
            TG_(int, 0x5B4) = best;
        }
    } else if (best != -1) {
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)((char *)p + 0x598), TG_(float, 0x598) + g_frameTime);
        if (t->value >= g_score3F75C4) {
            if (TG_(bool, 0x5A8)) {
                // MATCH_VOLATILE: the game loads the frame time first; VC orders the two globals itself in every plain form
                // (ten forms, i7a), as in 0x197260.
                p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_score3F75C0);
                if (found) {
                    char *ahead = ((char **)g_racerSlots73A1A8)[TG_(int, 0x5B4)];
                    if (*(int *)(ahead + 0x1920) != 0) {
                        ahead[0x1688] = 1;
                    } else {
                        char *me = TG_(char *, 0xC8);
                        if (*(int *)(me + 0x1920) == 1 && !me[0x1BC8] && !(*(float *)(me + 0x1BBC) > 0.0f)) {
                            unsigned pattern = g_flashPatterns[g_nextFlashPattern];
                            g_nextFlashPattern = (g_nextFlashPattern + 1) & 15;
                            float time = 0.5f + (g_aiRandom.Float() * 2.5f);
                            *(float *)(me + 0x1BC0) = 0.05f;   // esc622: the game's order (53 -> 47)
                            *(unsigned *)(me + 0x1BC4) = pattern;
                            me[0x1BC8] = 1;
                            *(float *)(me + 0x1BBC) = time;
                        }
                    }
                }
            } else {
                TG_(bool, 0x5A8) = true;
            }
        }
    }
    if (TG_(bool, 0x5A8) && TG_(int, 0x5B4) != -1 && (((char **)g_racerSlots73A1A8)[TG_(int, 0x5B4)])[0x18FA]) {
        ScoreTrackerClose((char *)p + 0x598);
        TG_(int, 0x5B4) = -1;
    }
}
#undef TG_

// ---- 0x192EA0 CB3Score::Prepare (slot=EAX, this=EDI; returns al = 1) --------------------------------
// Called by CVehicleModel's set-up
// (0x18D707) for each racer's score block (racer+0x10D0): the finished-score record, the racer back
// pointer (+0xC8, read by RaceProgressAhead), the boost bar, the combo, and the score-event slots.
#include "score/boostbar.h"
#include "camera/cameratuning.h"
#include "world/worldenv.h"
#include "gamemodes/gamemode.h"
#include "game/raceobj.h"

struct CB3Score { bool Prepare(int slot); };   // as vehiclemodel.cpp declares it (the game returns al = 1)
// The category minima of the score-event slots (b7x: floats, not vtables: src/core/gamedata.cpp).
extern float g_scoreEvtVt3F7550_[];     // 0x003F7550
extern float g_scoreEvtVt3F7560_[];     // 0x003F7560
extern float g_scoreEvtVt3F7570_[];     // 0x003F7570
extern float g_scoreEvtVt3A4A0C_[];     // 0x003A4A0C
extern float g_scoreEvtVt3F75A4_[];     // 0x003F75A4
extern float g_scoreEvtVt3F758C_[];     // 0x003F758C
extern float g_scoreEvtVt3F7580_[];     // 0x003F7580
extern float g_scoreEvtVt3F7598_[];     // 0x003F7598

#define S_(T, off) (*(T *)((char *)this + (off)))

// One 0x1C-byte score-event slot: category minima, kind, owner (this score block), time base from +0xC.
// The game stores the +0x13 byte before the owner / vtable stores when its value already sits in AL
// (records 0x374, 0x390, 0x564, 0x598, 0x5C4), after them when it is a byte immediate (0x3AC, 0x418): scheduling.
static __forceinline void InitScoreEvt(char *base, int at, float *minima, int kind, unsigned char b17)
{
    char *e = base + at;                 // e = +0x358-style record start (minima at +0xC)
    *(char **)(e + 0x18) = base;
    *(float **)(e + 0x0C) = minima;
    e[0x13] = (char)b17;
    *(int *)(e + 0x14) = kind;
    *(float *)(e + 0x00) = 0.0f;
    *(int *)(e + 0x04) = *(int *)(base + 0x0C);   // the time base, re-read for every record (the game does not cache it)
    *(float *)(e + 0x08) = 0.0f;
    e[0x10] = 0;
    e[0x11] = (char)0xFF;
    e[0x12] = (char)0xFF;
}

// The split a road node belongs to and the distance of a split along the course, read through typed records (i7a: with
// a `splits` pointer local VC loads it before the node index).
struct SSplitNode { short split; short rest[4]; };                          // CRoadNode's first word
struct SSplitTrack { char pad0[8]; const SSplitNode *nodes; };              // CRoadTrack
struct SSplitSeg { int id; const SSplitTrack *track; };                     // CRoadSeg
struct SSplitDist { float dist; float rest; };                              // g_raceState.splits
static __forceinline int NodeSplitOf(const SSplitSeg *seg, unsigned short node) { return seg->track->nodes[node].split; }
static __forceinline float SplitDist(int i) { return ((const SSplitDist *)g_raceState.splits)[i].dist; }

// FUNCTION: 0x00192EA0 ?Prepare@CB3Score@@ (MATCH, m4b 7 -> 0: `found` read through a volatile lvalue at its last use. Older: 7; m1b unchanged, 31 forms: 7-20; i7a 42 -> 7: a dead test on the racer pointer, typed records for the split distances, the real ai_016 bodies in the harness (KeyLookup never reads its ECX argument: a pinned stand-in shifts the stack slots). Left: the scratch register of the last split read, ~40 forms; h18a: KeyFind's stand-in without its idx pin, 43 -> 42; h9a unchanged: 18 forms; the real ai_016 callees linked in front of the
// harness give 42, KeyFind's stand-in without its four CONV_STACK pins 42 too: the link's 30 is not one callee; h3e no change, 17 forms: the key lookup as an inline helper (segment and index
// through out pointers 50, returned 104, a {segment, index} struct 80, &idx as the output 54), the racer through `slot`, a
// slots pointer or a g_world view 43. Left: racer in ESI first, `node` in found's slot, one register rotation; h1e 97 -> 43: InitScoreEvt's
// +0x13 byte after the vtable store (every record agrees now, no flag needed: 81), the six met-flags at +0x5B9 as a
// byte loop (VC's own `xor edx,edx` dword + word), no `grid` local (the racer's grid slot read twice), and a `node`
// copy of idx for KeyLookup as in KeyAcquire 0x174960 (h / idx slots as in the game). Left: `node` shares found's
// slot, the game's shares idx's (`mov [esp+18],ecx` onto itself); the racer in EAX at the start (game ESI), and the
// EAX/ECX/EDX rotation behind both. h1e tried: the whole KeyAcquire body inlined (stores of *flag appear, 69-76),
// CONV_EXPOSE(found) (node gets a third slot, 49), found through a pointer / reference, node at function scope,
// splits read twice (47), racer / bar locals, racers through g_racerSlots73A1A8. w18d 334 -> 97 (81 with a `tagFirst` flag that stored the +0x13 byte before or after the vtable store per record, dropped as a scheduling-only form; 0 MATCH lost): (1) the XMM0/XMM1 swap came from the start-key copy: the game copies the 16-byte vector with movaps (`CVec4 pos(((const CVec4 *)**(char ***)(this+0x294))->v)`), our scalar copy kept 0.0f live in XMM0; with the vector copy the zero lives longest and takes XMM1; (2) InitScoreEvt reads the time base inside the record (was an argument evaluated first); the +0x13 byte is stored first when its value already sits in AL (records 0x374/0x390/0x564/0x598/0x5C4), after the vtable store when it is a byte immediate (0x3AC, 0x418); (3) +0x528[i] is a float 0.0f store (movss xmm1) not an int zero; (4) the game has no `if (seg)` around the last-split store (null seg read, see comment); (5) split cursors stored through an `int *sp` (the racer pointer is re-read after the +0x34C store). Left: grid in EAX/ESI at the +0x34C store (game reloads +0x34C into ESI instead of keeping grid), the h/idx stack slots swapped (game h 0x14, idx 0x18, found 0x1C; ours idx 0x14, h 0x18; declaration order does not move them), the start (game loads the racer into ESI, stores, then lea esi,[edi+0xCC]; ours lea first), g_game read via EAX vs ECX, +0x5B9 dword + +0x5BD word zero stores use a second zero (xor edx,edx) in the game (memset(.,0,7) 3 more; ebx/bx in ours), loop-head padding. Tried before w18d: record store order, tb re-read per record, CVec4 zero stores, neg/sbb for !CanRestart, split zero runs, racer re-read)
bool CB3Score::Prepare(int slot)
{
    ((CB3FinishedScore *)this)->Prepare((short)slot);
    // i7a: the dead test (same value, no instruction left) makes the pointer more than a block-local temporary: it takes
    // slot's ESI as in the game, and the scratch registers behind it follow (42 -> 24).
    S_(CRacer *, 0xC8) = g_raceState.racers[slot] ? g_raceState.racers[slot] : 0;
    S_(CBoostBar, 0xCC).Reset();
    ScoreComboAttach(&S_(CScoreCombo, 0x124), S_(CRacer *, 0xC8));
    int notRestartable = !g_game.current->mode->CanRestart();
    S_(float, 0x280) = -1.0f;
    S_(float, 0x284) = -1.0f;
    S_(float, 0x288) = 0.0f;
    S_(float, 0x28C) = -1.0f;
    S_(float, 0x2C8) = 0.0f;
    S_(float, 0x2CC) = 0.0f;
    S_(char, 0x2C0) = 0;
    S_(char, 0x3CB) = 0;
    S_(char, 0x2C1) = 0;
    S_(float, 0x2D0) = -1.0f;
    S_(char, 0x2D4) = 0;
    S_(char, 0x2D5) = 0;
    S_(char, 0x2D6) = 0;
    S_(char, 0x2D7) = 0;
    S_(float, 0x2D8) = -1.0f;
    S_(int, 0x2DC) = 0;
    S_(int, 0x27C) = notRestartable;
    S_(CVec4, 0x2A0).v = _mm_setzero_ps();
    S_(CVec4, 0x2B0).v = _mm_setzero_ps();
    for (int o = 0x2E8; o < 0x308; o += 4)
        S_(int, o) = 0;
    S_(char, 0x308) = 0;
    S_(char, 0x309) = 0;
    S_(int, 0x30C) = 0;
    S_(int, 0x310) = 0;
    S_(int, 0x314) = 0;
    for (int o = 0x318; o < 0x338; o += 4)
        S_(int, o) = 0;
    S_(int, 0x338) = 0;
    S_(float, 0x33C) = -1.0f;
    S_(float, 0x340) = -1.0f;
    int *sp = &S_(int, 0x344);       // the split cursors: start, current, grid slot, half flag
    if (*(int *)(S_(char *, 0xC8) + 0x18D0) < 0 || g_raceState.numSplits <= 0) {   // the racer's grid slot
        sp[3] = -1;
        sp[2] = -1;
        sp[0] = -1;
    } else {
        sp[2] = *(int *)(S_(char *, 0xC8) + 0x18D0);
        sp[1] = *(int *)(S_(char *, 0xC8) + 0x18CC);
        sp[0] = sp[2];
        sp[3] = (sp[2] < g_raceState.numSplits / 2 + 1) - 1;
    }
    char *self = (char *)this;
    InitScoreEvt(self, 0x358, g_scoreEvtVt3F7550_, 0, 4);   // +0x358..+0x373
    S_(char, 0x3C8) = 0;
    S_(int, 0x354) = 0;
    InitScoreEvt(self, 0x374, g_scoreEvtVt3F7560_, 1, 4);
    S_(char, 0x3C9) = 0;
    InitScoreEvt(self, 0x390, g_scoreEvtVt3F7570_, 2, 4);
    S_(char, 0x3CA) = 0;
    InitScoreEvt(self, 0x3AC, g_scoreEvtVt3A4A0C_, 7, 3);
    S_(int, 0x3CC) = 0;
    S_(int, 0x3D0) = 0;
    S_(int, 0x3D4) = 0;
    S_(float, 0x3D8) = 0.0f;
    S_(float, 0x3DC) = 0.0f;
    S_(float, 0x3E0) = -1.0f;
    S_(float, 0x3E4) = -1.0f;
    for (int i = 0; i < 8; i++) {
        S_(unsigned char, 0x3E8 + i) = 0xFF;
        S_(float, 0x3F0 + i * 4) = 0.0f;
        S_(char, 0x410 + i) = 0;
    }
    InitScoreEvt(self, 0x418, g_scoreEvtVt3F75A4_, 6, 4);
    S_(int, 0x434) = 0;
    for (int i = 0; i < 6; i++) {
        S_(char, 0x438 + i) = 0;
        S_(float, 0x440 + i * 4) = -1.0f;
        S_(float, 0x458 + i * 4) = -1000.0f;
        S_(int, 0x470 + i * 4) = 0;
        S_(float, 0x488 + i * 4) = -1.0f;
        S_(float, 0x4A0 + i * 4) = -1.0f;
    }
    S_(int, 0xA4) = 0;
    S_(float, 0x4B8) = 0.0f;
    S_(float, 0x4BC) = -1.0f;
    S_(int, 0x4C0) = 0;
    S_(float, 0x4C4) = 0.0f;
    S_(float, 0x4C8) = -1.0f;
    S_(char, 0x4CC) = 0;
    S_(int, 0x4D0) = 0;
    S_(int, 0x4D4) = 0;
    S_(int, 0x5EC) = 0;
    S_(float, 0x5F0) = -1.0f;
    for (int i = 0; i < 6; i++) {
        S_(float, 0x4D8 + i * 4) = -1.0f;
        S_(char, 0x4F0 + i) = 0;
        S_(char, 0x4F6 + i) = 0;
    }
    S_(char, 0x4FC) = 0;
    S_(float, 0x500) = -1.0f;
    S_(char, 0x504) = 0;
    S_(char, 0x505) = 0;
    S_(char, 0x506) = 0;
    S_(char, 0x507) = 0;
    S_(int, 0x508) = 0;
    S_(int, 0x50C) = 0;
    for (int i = 0; i < 6; i++) {
        S_(float, 0x510 + i * 4) = -1.0f;
        S_(float, 0x528 + i * 4) = 0.0f;
        S_(float, 0x540 + i * 4) = -1.0f;
        S_(char, 0x558 + i) = 0;
        S_(char, 0x55E + i) = 0;
    }
    InitScoreEvt(self, 0x564, g_scoreEvtVt3F758C_, 3, 3);
    S_(int, 0x580) = -1;
    S_(float, 0x584) = -1.0f;
    S_(int, 0x588) = 0;
    S_(float, 0x58C) = -1.0f;
    S_(int, 0x590) = 0;
    S_(int, 0x594) = 0;
    InitScoreEvt(self, 0x598, g_scoreEvtVt3F7580_, 4, 3);
    S_(int, 0x5B4) = -1;
    S_(char, 0x5B8) = 0;
    for (int i = 0; i < 6; i++)              // the met-flags, one byte per opposing slot (RacerMet 0x233)
        S_(char, 0x5B9 + i) = 0;
    S_(char, 0x5BF) = 0;
    S_(float, 0x5C0) = -1.0f;
    InitScoreEvt(self, 0x5C4, g_scoreEvtVt3F7598_, 5, 3);
    S_(float, 0x5E8) = -1.0f;
    S_(int, 0x5F8) = -1;
    S_(float, 0x5F4) = 1.0f;
    S_(char, 0x5E4) = 0;
    S_(int, 0x5E0) = 0;
    S_(char, 0x5E5) = 0;
    S_(char, 0x5E6) = 0;
    S_(char, 0x5E7) = 0;
    S_(int, 0xA8) = 0;

    // distance from the racer's start key to the last split
    CVec4 pos(((const CVec4 *)**(char ***)(self + 0x294))->v);
    unsigned char flag;
    unsigned short found = 0xFF;
    unsigned short idx = 0xFF;
    CKeyHandle *h = 0;
    CRoadSeg *seg = 0;
    if ((pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f) && g_pickupState[5] > 0) {
        KeyFind(&h, &idx, &flag, (CKeyCtx *)&pos);
        if (h) {
            unsigned short node = idx;       // KeyLookup walks its own copy, as in KeyAcquire 0x174960
            seg = (CRoadSeg *)KeyLookup(idx, (unsigned)h, &node, (CKeyCtx *)&pos);
            found = node;
            ((CKeyHandle *)seg)->Score(node, (CKeyCtx *)&pos);
        }
    }
    // The game has no `if (seg)` here: with no start key found it reads through the null segment (low memory,
    // harmless on the Xbox). Kept as the game's code; a port must guard it (seg == 0 skips the store).
    // MATCH_VOLATILE (m4b, the only matching form found, 7 -> 0): `found` is in memory here either way; read through
    // a volatile lvalue, its index product stays in the register it was loaded into (EAX) and the node array takes EDX.
    int split = NodeSplitOf((const SSplitSeg *)seg, *(MATCH_VOLATILE unsigned short *)&found);
    S_(float, 0x5FC) = SplitDist(g_raceState.numSplits - 1) - SplitDist(split);
    *((char *)g_game.current->mode + 6) = 0;
    return true;
}
#undef S_

// ---- 0x1935F0 CB3Score::Update (progress=EAX) --------------------------------------------------------------
// mvploop20: MVP draft from the disassembly (0x1935F0-0x1941B5), replacing round 19's stand-in in
// playercarrumble.cpp. Left out: the takedown and crash-escape detectors 0x194A80 / 0x195490 (both add boost
// inline). The near-miss, tailgating and air detectors 0x194EE0 / 0x1959A0 / 0x196940 were drafted in
// mvploop53 (without them the player earned no boost in normal driving). Everything else is in, including the start countdown: state +0x27C 0 (grid) / 1 (rolling start) /
// 2 (racing), start time +0x280 against the world clock, race time +0xC, racer state +0x179C 0 -> 1.
#include "vehicle/vehiclesim.h"     // CVehicle::Func_1204C0 0x1204C0, Func_119C90 0x119C90
#include "ai/aiplanner.h"           // CAIPlanner::Reset 0x179760

struct CB3HUDManager;
extern CB3HUDManager  g_hudManager;                                     // 0x0054F900
void __stdcall HudSetAllStates(CB3HUDManager *hud);              // 0x00053620 (hud_009.cpp)
extern float g_scoreStartArg60E5CC;                     // 0x0060E5CC (the float 0x1204C0 gets at the start)
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
#define g_scoreRacerCount73A188 IN_OBJECT(g_world, 0x12b788, int *)  // 0x0073A188 (g_raceState+0x04) racers in the race
#define g_scoreNumPlayers731F90 IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90 local player cars
#define g_scorePlayerCars667E90 IN_OBJECT(g_world, 0x59490, char (*)[])  // 0x00667E90 CPlayerCar[2], stride 0x4AD0
#define g_scorePlayerFlows4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 CPlayerFlow[2], stride 0xC50
#define g_scoreMode4D4B8C IN_OBJECT(g_game, 0x2d9ec, char (*)[])  // 0x004D4B8C the mode object the air bonus is paid in
extern int   g_scoreAirPoints3A4A00[];                  // 0x003A4A00 points per air level

// Undefined slot views (LTCG keeps the calls virtual).
struct CMvpScoreFlow { virtual void v0(); virtual void v1(); virtual void v2(); virtual void Notify(int a, int b); };
struct CMvpScoreMode
{
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04();
    virtual void v05(); virtual void v06(); virtual void v07(); virtual void v08(); virtual void v09();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15();
    virtual int  CountsScore();                         // slot 16 (+0x40)
    virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21();
    virtual void v22(); virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26();
    virtual void v27(); virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31();
    virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35();
    virtual int  ModeKind();                            // slot 36 (+0x90)
    virtual int  ReplayType();                          // slot 37 (+0x94)
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42();
    virtual float BoostEarnScale();                     // slot 43 (+0xAC), CB3GameMode::GetBoostEarnScale
};
static inline CMvpScoreMode *ScoreMode() { return RawAt<CMvpScoreMode *>(g_session, 0x1B8); }

// ScoreTrackerClose: defined above DetectAndScoreTailgating (0x1959A0).

#define P_(T, off) (*(T *)(p + (off)))

// ---- mvploop53 (p556: harness-visible, the B3_MVP gate is gone): the boost-earning detectors ScoreUpdate calls at 0x193A04..0x193A32 -------------------------
// The mvploop20 draft above left them out, so the player earned boost only from oncoming/drift and the lap
// award (the bar stayed at level 1). Drafted from the disassembly; not matched. Score.cfg tuning (the .data
// image values):
extern float g_score3F73A0;        // 0x003F73A0 (5.0) air: tracker value before boost is paid
extern float g_score3F73A4;        // 0x003F73A4 (2.0) air: boost per unit
// 0x003F73C0 (2.0) near miss: clearance (m) between the two boxes = g_nearTrafficMargin (traffic/trafficcar.h)
extern float g_score3F73C4;        // 0x003F73C4 (30.0) near miss: minimum speed (mph)
extern float g_score3F73C8;        // 0x003F73C8 (30.0) near miss: streak ends below this speed (mph)
extern float g_score3F73CC;        // 0x003F73CC (60.0) near miss: boost per near miss
// g_boostMsgRange (0x003F73D0, 5.0, declared above): near miss: streak ends this long after the last one (s)
extern int   g_score3F7480;        // 0x003F7480 (20) near miss: points per streak count
extern int   g_score3F7490[];      // 0x003F7490 (100, 250, 500, 1000) air award points by level
extern int   g_score3F74E4[];      // 0x003F74E4 (5, 10, 15, 25) near-miss streak award points by level
extern float g_score3F75B4;        // 0x003F75B4 (15.0) tailgating: maximum distance (m)
extern float g_score3F75BC;        // 0x003F75BC (15.0) tailgating: maximum angle off the car ahead (deg)
extern float g_score3F75C0;        // 0x003F75C0 (15.0) tailgating: boost per second
extern float g_score3F75C4;        // 0x003F75C4 (0.5) tailgating: time behind before boost is paid (s)
extern const unsigned g_flashPatterns[16];             // 0x003A2638
extern int   g_nextFlashPattern;                        // 0x004A1E24
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#include "traffic/trafficcar.h"     // g_nearTraffic 0x649A8E, g_numNearTraffic 0x649B3C, g_trafficDrivers 0x625FB0

static inline float MvpMph(float v) { return v * g_k38994C; }   // 0x38994C

// The pending best-award message (+0x254 id, +0x258 points, +0x25C stamp) for a finished streak; the level
// (+0x429) is re-read at the end (the game's movsx after the calls). The game calls Max (0x11510) out of line
// here (esc444), so the helper itself sits under inline_depth(0) and calls Max directly, with the session's
// mode read by a macro (an inline accessor would become a call): f16a, a __forceinline wrapper around Max
// (MvpMaxOutOfLine) cost one argument temp and moved every EAX/ECX/EDX choice after it (0x194EE0 33 -> MATCH).
#pragma inline_depth(0)
#define MVP_SCORE_MODE() (*(CMvpScoreMode **)((char *)g_session + 0x1B8))
static __forceinline void MvpScoreStreakMessage(char *p, int pts, int msg)
{
    if (g_game.IsShowingReplay())
        return;
    if (P_(int, 0x254) > msg) {
        if (MVP_SCORE_MODE()->CountsScore() & 1)
            P_(int, 0x258) = Max(pts, P_(int, 0x258));
    } else {
        p[0x135] = 0;
        if (!P_(char *, 0x26C)[0x18FA]) {
            if (!(MVP_SCORE_MODE()->CountsScore() & 1))
                pts = 0;
            P_(int, 0x254) = msg;
            P_(int, 0x258) = Max(pts, P_(int, 0x258));
            P_(int, 0x25C) = *(int *)(P_(char *, 0x26C) + 0x10DC);
            bool *posted = (bool *)(p + 0x134);
            *posted = true;
            P_(int, 0x260) = (int)*(signed char *)(p + 0x429);
        }
    }
}
#pragma inline_depth()

static __forceinline void MvpScorePoints(char *p, int pts)
{
    if (ScoreMode()->CountsScore() & 1) {
        int n = (int)(float)pts;
        ProgressPointsA((CRaceProgress *)p) += n;   // esc543: the reference accessor (0x194EE0's `add [esi+0xb8],eax`)
        P_(int, 0xB8) += n;
    }
}

// f41a: the near-miss test's 2D vector, WITHOUT core/vec2.h's 8-byte alignment. With the aligned class the
// whole-program link made 0x195DD0 a NEED callee and its caller DetectAndScoreNearMiss 0x194EE0 padded its frame by
// 4 (`sub esp,0x10`; the game `sub esp,0xc`: link score 17 -> 0, relink f41a_x1). 0x195DD0's own code is the same
// with either type (707 in the link both ways; its `and esp,-16` comes from the CVec4 difference).
struct SNearVec2
{
    float x, y;

    SNearVec2() {}
    SNearVec2(float ax, float ay) : x(ax), y(ay) {}
    SNearVec2 operator+(const SNearVec2 &o) const { SNearVec2 r(x + o.x, y + o.y); return r; }
    SNearVec2 operator-(const SNearVec2 &o) const { return SNearVec2(x - o.x, y - o.y); }
    SNearVec2 operator*(const float &s) const { SNearVec2 r; r.x = x * s; r.y = y * s; return r; }
    SNearVec2 &operator*=(float s) { x *= s; y *= s; return *this; }
    float Dot(const SNearVec2 &o) const { return x * o.x + y * o.y; }
    // The squared distances add y first; matching (m15r): y's product built in the accumulator, which loads x first.
    float DotYX(const SNearVec2 &o) const { float r = y; r *= o.y; r = x * o.x + r; return r; }
};

// `c` in the frame of the axes a / b, moved to `at`.
static __forceinline SNearVec2 PlaceNear(const SNearVec2 &c, const SNearVec2 &a, const SNearVec2 &b, const SNearVec2 &at)
{
    float ay = a.y * c.x;
    float ry = b.y * c.y;
    ry += ay;
    ry += at.y;
    float rx = a.x;                    // matching (m14r): the product built in the accumulator
    rx *= c.x;
    rx = c.y * b.x + rx + at.x;
    return SNearVec2(rx, ry);
}

// m51x (147 kept, 24 builds): one `centre` for both cars, PlaceNear reading the position from memory, tw initialised by it and C *= thalf.x,
// D *= thalf.y give the game's frame and all slots, but 294: own.x is then computed before own.y and C.x / D.x sit one XMM register on.
// FUNCTION: 0x00195dd0 DetectNormalNearMiss (NONMATCHING 147; m15r 159 -> 147, 56 forms: DotYX's y product and own.y in accumulators.
// LEAD 294 with the GAME'S FRAME AND SLOTS (build/agent_m15r/n6.py r1): one `centre` for both cars, PlaceNear(c, a, b, const char *m) reads at.x / at.y as
// m + 0x40 / + 0x48 and places the traffic car too (`tw = PlaceNear(cr, cx, dr, tc + 0x60)`), `C *= thalf.x; D *= thalf.y;` without `th`. Left there: own.y
// before own.x with B.x spilled (a border between them 489, y written first 302), tw's C.x loaded last, `v = (C + D) - (A + B); v.x += d.x; v.y += d.y;`
// gives the game's copies for v but joins the arms' tails (425).
// m14r 246 -> 159, 47 forms:one product of each x sum built in its own accumulator (`rx = a.x; rx *= c.x; rx = c.y * b.x + rx + at.x;`: 181, the same for tw.x: 159; for the y sums 199-217). Left: the slots of centre / thalf / tcentre (game: centre and tcentre share [esp+0x18], thalf [esp+0x10]; one variable read through the reference gives that but 435), `at` read from memory (as two const float &: right, but the frame shrinks, 534), a.y copied in ry, v built before d is added (339-431). centre / tcentre in blocks 474-653, a block from centre, thalf, tcentre, tw or v to the end 159. m12r unchanged, 30 forms: `v = (C + D) - (A + B); v += d;` as initialiser gives the game's v / w slots but 291;m9r unchanged, 11 forms of PlaceNear: y before x and one shared c.y * one 246, `* one` on a.y, b.y or c.x 355-401; m8r 306 -> 246, ~65 forms: an extent vector of its own in a block for each car (296), C, D and thalf read through const references in the transform and the scales (263), the last test as `if (..) return true; return false;` (246). Left: PlaceNear's products (the game does y before x and spills B.x), centre at [esp+0x38] for [esp+0x18]; m4b 329 -> 306, 43 forms: centre passed through a const reference stays in memory, as in the game (at [esp+0x38], the game [esp+0x18]); tcentre too 536, own field by field 515-543;m2b 407 -> 329, 42 forms: one boxMin for both cars (rule 44: 358), C declared before D (335), A before B
// (330), C scaled whole (329). No gain on top: one centre for both 399-411, an extent vector apart from half 358-405, boxMax locals
// 347-370, tw through PlaceNear 426, own assigned field by field 519-546, volatile centre 381-415. i9a 489 -> 407, ~900 generated forms: operator- and the placing helper
// build their result in the constructor, boxMin's fields assigned, B before A, thalf / tcentre assigned after their declaration, the
// racer's length first in `reach`. Left: `centre` (and own.y) in memory at [esp+0x18] in the game's transforms, ours in XMM: the game
// adds half + min into a fresh register (`movaps xmm0,xmm3; addss xmm0,xmm2`), ours into min's. Older: i3a 563 -> 489, ~1,400 climbed forms: half and centre assigned after their
// declaration, the racer's box centre placed by an inlined helper, one edge vector for all four tests, the lengths through Dot. h18a unchanged, 75 forms: SNearVec2's operators through the constructor 637-743,
// half scaled in place 629, B built in one statement 582, own.y first 592; h11a 707 -> 563 (~3000 climbed forms, h10a's body): the four
// half axes are read whole into A / B / C / D and scaled in place, the transforms use them; one dot product member.
// Before: harness-visible draft from the disassembly (mvploop53, p556); progress=EAX, traffic driver=ECX, returns al;
// esc467 1165 -> 707: rewritten in the game's forms: the height test on a CVec4 difference (subps, .y from the
// stack), every box half/centre/axis/corner/edge vector a SNearVec2 operator temporary (copied out through integer
// registers), the margin re-read for the final test, the edge-test arms in the game's order. Left: the game copies
// `centre` into its own slot pair ([esp+0x18]) and reads it from memory in the transforms; ours keeps it in XMM and
// uses ESI for one copy-out (push esi); frame 0x4c vs 0x50. w18d, no change (707): the game's order is half.x first
// (sub, store, copy through EDX) where ours subtracts y first; centre.x/.y live in the slot pair [esp+0x18]/[+0x1C]
// and are read as memory operands (XMM pressure: all of XMM0-7 are live there), the A/B axes are stored to
// [esp+0x20..0x2C] right after own.y/own.x; the game rematerialises the zero (xorps) at each of the three
// `0.0f >` tests, ours CSEs it; the second half of the function (the corner/edge projections) is already the same
// shape, 7 of the 8 jumps agree.)
// 2D (x/z) test of the racer's model box against the traffic car's: within +-4 m of height, and the closest
// corner/edge distance under g_nearTrafficMargin.
#define NM_F(b, o) (*(const float *)((b) + (o)))
bool DetectNormalNearMiss(char *p, char *tc)
{
    char *r = P_(char *, 0xC8);
    CVec4 d4(_mm_sub_ps(((const CVec4 *)(tc + 0xA0))->v, ((const CVec4 *)(r + 0x40))->v));
    if (d4.y > 4.0f || -4.0f > d4.y)
        return false;
    const char *mb = *(char **)(r + 0x50);                     // the racer's model: box max +0xE80, min +0xE90
    SNearVec2 boxMin;
    boxMin.x = NM_F(mb, 0xE90);
    boxMin.y = NM_F(mb, 0xE98);
    SNearVec2 half;
    {
        SNearVec2 ext;
        ext = SNearVec2(NM_F(mb, 0xE80), NM_F(mb, 0xE88)) - boxMin;
        half = ext * 0.5f;
    }
    SNearVec2 centre;
    centre = boxMin + half;
    SNearVec2 A(NM_F(r, 0x10), NM_F(r, 0x18));                 // own axes (row 0, row 2), scaled to half axes below
    SNearVec2 B(NM_F(r, 0x30), NM_F(r, 0x38));
    const SNearVec2 &cr = centre;                              // matching (m4b): the reference keeps centre in memory, as in the game
    SNearVec2 own = PlaceNear(cr, A, B, SNearVec2(NM_F(r, 0x40), NM_F(r, 0x48)));
    B *= half.y;
    A *= half.x;
    const char *tb = *(char **)(tc + 0xB0);
    boxMin.x = NM_F(tb, 0xE90);                                // the traffic model's box now
    boxMin.y = NM_F(tb, 0xE98);
    SNearVec2 thalf;
    {
        SNearVec2 ext;
        ext = SNearVec2(NM_F(tb, 0xE80), NM_F(tb, 0xE88)) - boxMin;
        thalf = ext * 0.5f;
    }
    SNearVec2 tcentre;
    tcentre = thalf + boxMin;
    SNearVec2 C(NM_F(tc, 0x70), NM_F(tc, 0x78));               // the traffic car's axes
    SNearVec2 D(NM_F(tc, 0x90), NM_F(tc, 0x98));
    SNearVec2 tw;
    const SNearVec2 &cx = C;                                   // matching (m8r): the transform and the scales read through references
    const SNearVec2 &dr = D;
    tw.x = cx.x;                                               // matching (m14r): as in PlaceNear
    tw.x *= tcentre.x;
    tw.x = tcentre.y * dr.x + tw.x + NM_F(tc, 0xA0);
    tw.y = cx.y * tcentre.x + dr.y * tcentre.y + NM_F(tc, 0xA8);
    const SNearVec2 &th = thalf;
    C *= th.x;
    D *= th.y;
    SNearVec2 d;
    d = tw - own;
    float reach = g_nearTrafficMargin + (Sqrt(half.Dot(half)) + Sqrt(thalf.Dot(thalf)));
    if (reach < Sqrt(d.Dot(d)))
        return false;
    if (0.0f > d.Dot(A)) { A *= -1.0f; }                       // own axes towards the traffic car
    if (0.0f > d.Dot(B)) { B *= -1.0f; }
    if (d.Dot(C) >= 0.0f) { C *= -1.0f; }                      // its axes towards us
    if (d.Dot(D) >= 0.0f) { D *= -1.0f; }
    SNearVec2 v;
    v = ((C + D) - (A + B)) + d;                               // nearest corner to nearest corner
    float best = v.Dot(v);
    SNearVec2 w;                                               // from the nearest point of the edge tested
    float e = v.Dot(D);
    if (e >= 0.0f) {
        e /= D.Dot(D);
        w = v - D * e;
        float d2 = w.DotYX(w);
        if (best > d2) best = d2;
    } else {
        float f = v.Dot(C);
        if (f >= 0.0f) {
            f /= C.Dot(C);
            w = v - C * f;
            float d2 = w.DotYX(w);
            if (best > d2) best = d2;
        }
    }
    {
        float g = v.Dot(B);
        if (0.0f > g) {
            g /= B.Dot(B);
            w = v - B * g;
        } else {
            float h = v.Dot(A);
            if (!(0.0f > h))
                goto done;
            h /= A.Dot(A);
            w = v - A * h;
        }
        float d2 = w.DotYX(w);
        if (best > d2) best = d2;
    }
done:
    if (g_nearTrafficMargin * g_nearTrafficMargin > best)      // not `return a > b;`: the game shares the early exits' `return false`
        return true;
    return false;
}
#undef NM_F

// ThresholdUpdate 0x192D20's body, expanded inline by the near-miss scorer (esc594).
static __forceinline void ThresholdUpdateInl(CThresholdTracker *t, float v)
{
    CThresholdTracker &self = *t;
    self.prevValue = self.value;
    self.value = v;
    self.stamp = self.owner->time;
    int n = self.count;
    if (self.level < n - 1 && n != 0) {
        const float *p = self.thresholds + n;
        do {
            p--;
            n--;
            if (*p <= v) {
                self.prevLevel = self.level;
                self.level = (signed char)n;
                break;
            }
        } while (n != 0);
    }
}

// FUNCTION: 0x00194ee0 DetectAndScoreNearMiss (f16a 33 -> MATCH: MvpScoreStreakMessage is defined under
// inline_depth(0) and calls Max directly, as the matched twin 0x196BE0 does, instead of through the __forceinline
// wrapper MvpMaxOutOfLine: the wrapper's argument temp was the "one step off" below and the EBP-for-EBX home of
// 0x74. History: f5b 39 -> 33: MvpScoreStreakMessage stores +0x134
// through a named `bool *posted` as the matched twin 0x196BE0 does (the +0x429 load now follows it as in the game).
// Left: 0x74 hoisted into EBP (game EBX; VC hoists it for a literal too) and the else arm's temps one step off (game
// racer ECX / flag AL / session EDX / mode ECX / vtable EAX, the twin's pattern; ours EAX / CL / ECX / ECX / EDX);
// f5b no change: bool / CRacer* typed reads, the session expression written out, the helper expanded by hand with a
// literal id. esc594 94 -> 39: the boost tail through a CBoostBar pointer
// (94 -> 54; raw-offset `t = field; t += add` forms reached 76), the +0x418 tracker update as ThresholdUpdate
// 0x192D20's body inlined (ThresholdUpdateInl through a CThresholdTracker pointer, v converted once first: 54 -> 47)
// with the +0x428 flag stored through `p` (a char store through the other pointer keeps the tracker loads below it,
// the game's order; `tr->f10 = 1` let them rise: 47 -> 39). Left: the streak message block loads +0x429 before the
// +0x258/+0x134 stores (game after) and the EAX/ECX/EDX rotation that follows; tried esc594: level through the tracker
// pointer / an inline accessor, *(bool *) for +0x134 (all 39), f10 store before v (51), MvpInlineBoost in the bar form
// (costs 0x194A80 152 -> 187, 0x195490 39 -> 48; kept raw); esc543 129 -> 94: the +0x4C add through the inline reference
// accessor ProgressPointsA (as the takedown scorer does) keeps the +0xB8 load below that store, so the game's
// `add [esi+0xb8],eax`; tried esc543: the level / +0x134 flag through inline reference accessors (94, no change; the
// game still loads +0x429 after the +0x134 store, ours right after the Max call). 172, esc444 from 502: MvpScorePoints/MvpScoreStreakMessage/
// ScoreTrackerClose were out of line in ours, inlined in the game (__forceinline; that alone fixed conv DIFF
// EAX -> the game's ESI), Max out of line through MvpMaxOutOfLine (inline_depth(0)), the streak message's level
// re-read at the end, `P_(0x254) > msg` arm first, the boost in MvpInlineBoost's form, the slot search with the
// game's goto exits, `signed char lvl`, `!(mph >= K)`. Left: tc stays in ECX across the DetectNormalNearMiss call
// in ours (our 0x195DD0, score 1165 and not CVec4-shaped yet, leaves ECX alone; the game's clobbers it, so tc
// is in EDI, slot in EBP and k in a stack slot); the 0x4C/0xB8 point adds (`add [esi+0xb8],eax` in the game;
// pointer locals and per-statement casts gave the same). progress=ESI)
// Up to 8 traffic cars seen near (+0x3E8 ids, +0x3F0 last-near times, +0x410 armed flags). A car that was near
// and has been left behind counts one near miss: boost g_score3F73CC (the inlined CBoostBar::Add, no replay
// test), points count*20, the streak tracker +0x418 steps up its level. The streak ends 5 s after the last one
// or below 30 mph and pays g_score3F74E4[level] (message 0x74).
void DetectAndScoreNearMiss(char *p)
{
    float mph = MvpMph(*(float *)(P_(char *, 0xC8) + 0x64));
    int slot = *(signed char *)(P_(char *, 0xC8) + 0x19BC);
    int n = g_numNearTraffic[slot];
    for (int k = 0; k < n; k++) {
        unsigned char id = g_nearTraffic[slot][k];
        char *tc = (char *)g_trafficDrivers + id * 0x180;
        if (!DetectNormalNearMiss(p, tc))
            continue;
        char *veh = *(char **)(tc + 0x10C);
        if (veh)
            id = (unsigned char)veh[0x177];
        if (!(mph >= g_score3F73C4))
            continue;
        int i;
        for (i = 0; i < 8; i++)
            if ((unsigned char)p[0x3E8 + i] == id) {
                P_(float, 0x3F0 + i * 4) = P_(float, 0xC);
                goto next;
            }
        for (i = 0; i < 8; i++)
            if ((signed char)p[0x3E8 + i] == -1) {
                p[0x3E8 + i] = (char)id;
                P_(float, 0x3F0 + i * 4) = P_(float, 0xC);
                goto arm;
            }
        {                                               // full: replace the oldest one older than the last frame
            float t = P_(float, 0x3DC);
            i = -1;
            for (int j = 0; j < 8; j++)
                if (t > P_(float, 0x3F0 + j * 4)) {
                    t = P_(float, 0x3F0 + j * 4);
                    i = j;
                }
            if (i < 0)
                continue;
        }
        p[0x3E8 + i] = (char)id;
        P_(float, 0x3F0 + i * 4) = P_(float, 0xC);
    arm:
        p[0x410 + i] = 1;
    next:;
    }
    if (P_(int, 0x3D0) != 0 && (P_(float, 0x3E0) + g_boostMsgRange < P_(float, 0xC) || mph < g_score3F73C8)) {
        P_(float, 0x3E4) = P_(float, 0xC);
        P_(int, 0x3D0) = 0;
        signed char lvl = p[0x429];
        if (lvl >= 0) {
            MvpScorePoints(p, g_score3F74E4[lvl]);
            MvpScoreStreakMessage(p, g_score3F74E4[(signed char)p[0x429]], 0x74);
        }
        ScoreTrackerClose(p + 0x418);
    }
    for (int i = 0; i < 8; i++) {
        if ((signed char)p[0x3E8 + i] == -1)
            continue;
        if (P_(float, 0x3DC) > P_(float, 0x3F0 + i * 4) && p[0x410 + i]) {
            p[0x410 + i] = 0;
            P_(int, 0x3D0)++;
            P_(int, 0x3CC)++;
            float boost = g_score3F73CC;
            do {                                                            // (MvpInlineBoost's form)
                if (g_session) {
                    CMvpScoreMode *m = ScoreMode();
                    if (m && (m->ModeKind() == 6 || m->ReplayType() == 3 || m->ReplayType() == 4 ||
                              m->ReplayType() == 5))
                        break;
                }
                float add = (P_(float, 0x118) + P_(float, 0x114)) * boost;  // bar +0x4C bonus, +0x48 multiplier
                if (g_session && ScoreMode())
                    add = ScoreMode()->BoostEarnScale() * add;
                CBoostBar *bar = (CBoostBar *)(p + 0xCC);                  // CBoostBar::Add's tail (esc594)
                bar->m_earned += add;
                bar->m_fill += add;
                if (bar->m_fill > bar->m_size)
                    bar->m_fill = bar->m_size;
            } while (0);
            MvpScorePoints(p, P_(int, 0x3D0) * g_score3F7480);
            CThresholdTracker *tr = (CThresholdTracker *)(p + 0x418);     // ThresholdUpdate 0x192D20 inlined
            float v = (float)P_(int, 0x3D0);
            p[0x428] = 1;                                                   // tracker +0x10
            ThresholdUpdateInl(tr, v);
            P_(float, 0x3E0) = P_(float, 0xC);
        }
        if ((signed char)p[0x3E8 + i] != -1 && P_(float, 0x3F0 + i * 4) + 1.0f < P_(float, 0x3DC))
            p[0x3E8 + i] = (char)0xFF;
    }
    P_(float, 0x3DC) = P_(float, 0xC);
}

// 0x1959A0 DetectAndScoreTailgating: the matched definition is above.

#define P_(T, off) (*(T *)(p + (off)))

// ---- mvploop56: the takedown and crash-escape detectors (0x193A04 / 0x193A10) ------------------------------
extern float g_score3F73D4;             // 0x003F73D4 (8.0) crash near miss: corner distance (m)
extern float g_score3F73D8;             // 0x003F73D8 (1.0) crash escape: time after leaving the wreck (s)
extern float g_score3F73DC;             // 0x003F73DC (3.0) crash escape: time between two escapes of one slot (s)
extern float g_score3F73E0;             // 0x003F73E0 (70.0) crash escape: minimum speed (mph)
extern float g_score3F73E4;             // 0x003F73E4 (120.0) crash escape: boost
extern float g_score3F73F0;             // 0x003F73F0 (0.3) takedown: time before it counts (s)
extern float g_score3F73F4;             // 0x003F73F4 (15.0) takedown: boost per second
extern float g_score3F7408;             // 0x003F7408 (0.5) takedown: timer reset after the rival recovers (s)
extern int   g_score3F74CC[];           // 0x003F74CC (5, 10, 15) takedown points by grade
#define g_mvpProx64B310 IN_OBJECT(g_world, 0x3c910, unsigned char (*)[])  // 0x0064B310 per-slot near lists (16 ids per slot), counts at +0x60
#define g_mvpSlotCars64B380 IN_OBJECT(g_world, 0x3c980, char (*)[])  // 0x0064B380 racer slot records (0x30 each), car at +0xC
#define g_mvpFlowCars731E90 IN_OBJECT(g_world, 0x123490, char *(*)[])  // 0x00731E90 flow (traffic) cars by id

// h11a: __forceinline: the game has no copy of it, and the whole-program link called it out of line (0x194A80).
static __forceinline bool MvpModePaysBoost()
{
    if (g_session) {
        CMvpScoreMode *m = ScoreMode();
        if (m && (m->ModeKind() == 6 || m->ReplayType() == 3 || m->ReplayType() == 4 || m->ReplayType() == 5))
            return false;
    }
    return true;
}
// The inlined CBoostBar::Add of the detectors: (bonus + multiplier) * boost * mode scale into earned and fill.
static __forceinline void MvpInlineBoost(char *p, float boost)
{
    if (!MvpModePaysBoost())
        return;
    float add = (P_(float, 0x118) + P_(float, 0x114)) * boost;
    if (g_session && ScoreMode())
        add = ScoreMode()->BoostEarnScale() * add;
    P_(float, 0x108) += add;    // (esc594: the CBoostBar-pointer form of 0x194EE0 costs here: 0x194A80 152 -> 187,
    P_(float, 0x104) += add;    //  0x195490 39 -> 48)
    if (P_(float, 0x104) > P_(float, 0x100))
        P_(float, 0x104) = P_(float, 0x100);
}

// The entity manager's block that holds the racer slots, as the strength reducer needs it: racers[] at the same member
// offset (+0x528) as the progress object's takedown timers gives the game's `mov ecx,0x739C80; sub ecx,esi`.
struct CWorldRaceBlock
{
    char    pad000[0x528];
    CRacer *racers[kMaxRacers];         // +0x528 (0x73A1A8)
};
struct CWorldRaceView
{
    char            pad00000[0x12B280];
    CWorldRaceBlock race;               // +0x12B280 (0x739C80)
};

// True when the car of progress object `prog` was rammed within the last `window` seconds: `off` is the car's hit time
// (+0x1598 / +0x1690), < 0 = never. The car pointer is re-read at each use, as in the game.
static __forceinline bool CarHitWithin(const char *prog, int off, float window)
{
    if (0.0f > *(const float *)(*(const char *const *)(prog + 0xC8) + off))
        return false;
    if (*(const float *)(*(const char *const *)(prog + 0xC8) + 0x10DC) > *(const float *)(*(const char *const *)(prog + 0xC8) + off) + window)
        return false;
    return true;
}

// FUNCTION: 0x00194a80 DetectNonSlamTakedowns (MATCHING m15r, 8 -> 0, 58 forms: the grade sum's frame time and the +0x57C pointer read through
// volatile, the old value through a reference, a block copy of `p` for the grade block (that alone turns `[edi+ecx]` in the loop). History: m8r unchanged, ~58 forms: BLOCK_BORDER after the +0x56C copy 5 (the 0x57C load / store order wrong instead), volatile g_frameTime 11, `racers[p ? i : i]` 47; the [edi+ecx] order never turned; m4b unchanged, 50 forms: `if (numRacers > 0)` in front of the loop 65-69, volatile g_frameTime 11, ternaries on the index 47-216, a second pointer to p 8;m2b unchanged, 12 forms; m1b unchanged, 48 forms, a volatile g_frameTime 11; k1a unchanged, 11 forms of the grade sum: 8-55; i3a unchanged, 168 generated forms; h4e no change, ~180 forms: the grade block as an inline of
// ThresholdUpdate 0x192D20 and the tail as an inline reset 8-44, volatile g_frameTime 11 (fixes the sum, moves the EDX
// load), a second name for `p` fixes `[edi+ecx]` but flips the timer sum (7, not applied); h3e 152 -> 8: (1) the racer slots read as a nested member of
// g_world whose innermost offset equals the timers' (+0x528): the game's preheader and `[edi + ecx]` read (194 alone);
// (2) the four rammed tests as CarHitWithin (88), which takes the progress object and re-reads its car pointer
// (racer + 0x10D0 is racer i's own progress object): the game's second [racer+0x1198] load, and the register homes once
// no `own` local is left (23, 8 with the plain sum). Left: `[edi+ecx]` base / index order, and the grade sum loads
// g_frameTime first in the game (`movss xmm0,[g_frameTime]; mov ecx,[esi+0x564]; addss xmm0,[esi+0x564]`). About 50 forms
// of that sum: 8, or 11-50 (operand order, redundant parentheses alone and in pairs over the function's sums, `g = dt;
// g += ..`, references, inline helpers, a nested timer struct, the clock as a member of g_world).
// Superseded notes:
// esc456 369 -> 152: if/else arms instead of `continue`, the partner window = MaxF(1.0f, 1.0f) (the game's maxss of two
// 1.0 slots), `p = 0` / `else if` / `else p = ..` partner chains, the grade search as a walking pointer (`t--`). Left:
// the game strength-reduces the racer read onto the timer pointer (edi = timer, racer = [edi + (slots - 0x528 - p)]),
// ours indexes slots[i] and keeps the timer pointer in memory; regalloc follows. Tried: HitWithinSecond helper for the
// rammed tests (231: CSEs the game's second [racer+0x1198] load), timer as a macro (no local; 152, same), racer/timer
// declaration order, operand order of `g` and the timer add (no change)
// f12b: the game's preheader is `mov ecx,0x739C80 / sub ecx,esi / lea edi,[esi+0x528]` after the loop guard
// (0x739C80 = racers - 0x528), with i in memory, racer in EDX and partnerA in EBP. Tried: g_raceState.racers[i] /
// numRacers instead of the raw externs (kept, same code); a walking `CRacer **slot` (195); a walking `timer++` (232);
// both walking (229; with timer[6] / timer[-6] 222: this gives the delta form `mov eax,racers / sub eax,ebp`, but the
// timer is set up before the guard, takes EBP and pushes partnerA into memory). The game's form is compiler-made
// strength reduction of slots[i] onto the timer family; what makes VC reduce a global array index is not found.
// f42g (diffiv MISSING lead `0x739C80 - esi`, f42d's nested-member rule; 152 holds): the racer read as a member
// at +0x528 of a struct view placed at `(char *)&g_raceState - 0x504` (plain, through a pointer local, nested
// 0x20 + 0x508): 152, the same code (the constant offset folds into g_raceState + 0x24). The same view as its
// own extern object (an undefined `g_raceOuter739C80`, racers at +0x528, with or without numRacers through
// it): 194, different code, not checked row by row. A stand-alone `extern char *g_racers73A1A8[8]`: 152.
// Not tried: a harness-defined object at 0x739C80 holding g_raceState at +0x504 for the whole TU.
// h1e: slots[i] written at every use (223, with the timer the same way 218), re-read after partnerA 188, read inside
// the flag arm 153, through a reference 152: none makes VC reduce the global index.
// Per racer i: while i's takedown flag (+0x55E[i]) is up and neither car was rammed in the last second, the timer
// +0x528[i] (start +0x540[i]) runs; past 0.3 s it is our takedown of i (+0x580 = i): the grade time +0x564 grows,
// the grade +0x575 steps up the table at +0x570, boost 15/s goes into the bar. The first frame without one pays
// the grade's points (ScoreComboStep 0x19A050) and resets the tracker.
void DetectNonSlamTakedowns(char *p)
{
    bool found = false;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *racer = (char *)((CWorldRaceView *)&g_world)->race.racers[i];
        float *timer = &P_(float, 0x528 + i * 4);
        if (p[0x55E + i]) {
            float win = MaxF(1.0f, 1.0f);    // the game's `maxss` of two 1.0 slots
            char *partnerA;                  // our last partner, within the window
            if (P_(float, 0x5F0) == -1.0f)
                partnerA = 0;
            else if (P_(float, 0xC) > P_(float, 0x5F0) + win)
                partnerA = 0;
            else
                partnerA = P_(char *, 0x5EC);
            char *partnerB;                  // racer i's last partner, within the window
            if (*(float *)(racer + 0x16C0) == -1.0f)
                partnerB = 0;
            else if (*(float *)(racer + 0x10DC) > *(float *)(racer + 0x16C0) + win)
                partnerB = 0;
            else
                partnerB = *(char **)(racer + 0x16BC);
            bool rammed = false;
            if (partnerB == P_(char *, 0xC8)) {
                // racer + 0x10D0: racer i's progress object (a named pointer for it: 219)
                if (CarHitWithin(racer + 0x10D0, 0x1598, 1.0f) || CarHitWithin(racer + 0x10D0, 0x1690, 1.0f))
                    rammed = true;
            }
            if (partnerA == racer && (CarHitWithin(p, 0x1598, 1.0f) || CarHitWithin(p, 0x1690, 1.0f))) {
                *timer = 0.0f;
            } else if (rammed) {
                *timer = 0.0f;
            } else {
                if (*timer == 0.0f)
                    P_(float, 0x540 + i * 4) = P_(float, 0xC);
                *timer = *timer + g_timeStep;
                if (*timer >= g_score3F73F0) {
                    found = true;
                    P_(int, 0x580) = i;
                }
            }
        } else if (*timer > 0.0f && P_(float, 0xC) > P_(float, 0x510 + i * 4) + g_score3F7408) {
            *timer = 0.0f;
        }
    }
    char *self = p;
    if (found) {
        char *p = self;                 // matching (m15r): a copy for this block, it turns the loop's `[edi+ecx]` above
        const float &old = P_(float, 0x564);
        // volatile: the frame time is loaded first, and +0x57C only behind the sum
        float g = *(MATCH_VOLATILE float *)&g_frameTime + old;
        P_(float, 0x56C) = old;
        P_(float, 0x564) = g;
        P_(int, 0x568) = *(int *)(*(char *MATCH_VOLATILE *)(p + 0x57C) + 0xC);
        signed char grade = (signed char)p[0x575];
        int n = (signed char)p[0x577];
        if (grade < n - 1 && n != 0) {
            float *t = P_(float *, 0x570) + n;
            while (n != 0) {
                n--;
                t--;
                if (g >= *t) {
                    p[0x576] = grade;
                    p[0x575] = (char)n;
                    break;
                }
            }
        }
        MvpInlineBoost(p, *(MATCH_VOLATILE float *)&g_frameTime * g_score3F73F4);
        p[0x574] = 1;
        char *victim = ((char **)g_racerSlots73A1A8)[P_(int, 0x580)];
        if (*(int *)(victim + 0x1920) == 1)
            *(float *)(victim + 0x1654) = *(float *)(victim + 0x10DC);
        return;
    }
    if (!p[0x574])
        return;
    int grade = (signed char)p[0x575];
    if (grade != -1)
        ScoreComboStep((CScoreCombo *)(p + 0x124), 0, ((CRacer **)g_racerSlots73A1A8)[P_(int, 0x580)],
                       g_score3F74CC[grade], grade);
    P_(float, 0x56C) = P_(float, 0x564);
    p[0x576] = p[0x575];
    P_(int, 0x568) = *(int *)(P_(char *, 0x57C) + 0xC);
    P_(float, 0x564) = 0.0f;
    p[0x574] = 0;
    p[0x575] = (char)0xFF;
}

// (DetectCrashNearMiss 0x1965F0 below is harness-visible, p553.)

#define P_(T, off) (*(T *)(p + (off)))
#define g_mvpSlotCars64B380 IN_OBJECT(g_world, 0x3c980, char (*)[])  // 0x0064B380 racer slot records (0x30 each), car at +0xC

// Record the nearest crash distance of slot idx (+0x4A0[idx], -1 = none).
static __forceinline bool MvpCrashNearRecord(char *p, int idx, float d)
{
    float &r = P_(float, 0x4A0 + idx * 4);
    if (r == -1.0f || r > d)
        r = d;
    return true;
}

// FUNCTION: 0x001965f0 DetectCrashNearMiss
// Is the wreck (matrix wreckMat, model box wreckBox) near us and not behind: flat centre distance under 8 + 20 m,
// 60 degrees either side of our heading; then within 8 m centre to centre or bumper to bumper (front/back
// points of both boxes along the headings). Keeps the nearest distance in +0x4A0[idx].
// progress=ESI, idx=EDI, ret 8: __stdcall (the callee pops the two stack args). esc246 (ddc body): the flat
// vectors written out (y = 0 after each subtraction, one reused `delta`/`offset`), the slot object read
// from g_racerSlotObjs64B38C.
bool __stdcall DetectCrashNearMiss(char *p, int idx, const CMatrix *wreckMat, const char *wreckBox)
{
    char *own = P_(char *, 0xC8);
    CVec4 ownPos;
    ownPos.v = ((const CVec4 *)(own + 0x40))->v;
    CVec4 wreckPos;
    wreckPos.v = wreckMat->row[3].v;
    CVec4 delta = Vec4Sub(wreckPos, ownPos);
    delta.y = 0.0f;
    float dist = delta.NormaliseLength();
    if (dist > g_score3F73D4 + 20.0f)
        return false;
    char *ownCar = *(char **)(g_racerSlotObjs64B38C + *(signed char *)(own + 0x19BC) * 0x30);
    CVec4 heading = *(const CVec4 *)(ownCar + 0xC0);
    heading.y = 0.0f;
    heading.Normalise();
    if (0.5f > delta.Dot(heading))
        return false;
    if (g_score3F73D4 > dist)
        return MvpCrashNearRecord(p, idx, dist);
    const char *ownBox = *(char **)(own + 0x50) + 0xE80;
    CVec4 offset;
    offset = *(const CVec4 *)(own + 0x30) * *(const float *)(ownBox + 0x18);       // front / back bumper points
    CVec4 ownFront = Vec4Add(ownPos, offset);
    offset = *(const CVec4 *)(own + 0x30) * *(const float *)(ownBox + 0x8);
    CVec4 ownBack = Vec4Add(ownPos, offset);
    offset = wreckMat->row[2] * *(const float *)(wreckBox + 0x18);
    CVec4 wreckFront = Vec4Add(wreckPos, offset);
    offset = wreckMat->row[2] * *(const float *)(wreckBox + 0x8);
    CVec4 wreckBack = Vec4Add(wreckPos, offset);
    float gap;
    delta = Vec4Sub(ownFront, wreckFront);
    delta.y = 0.0f;
    if (g_score3F73D4 > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownFront, wreckBack);
    delta.y = 0.0f;
    if (g_score3F73D4 > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownBack, wreckFront);
    delta.y = 0.0f;
    if (g_score3F73D4 > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownBack, wreckBack);
    delta.y = 0.0f;
    if (g_score3F73D4 > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    return false;
}

// The game calls CVec4::Length (0x13C10) out of line in the racer loop only (this=EAX = the Vec4Sub temp,
// call at 0x19560E); the traffic loop inlines it. `inline` makes the wrapper a COMDAT (esc327/esc174).
inline __declspec(noinline) float CrashLengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00195490 DetectAndScoreCrashEscape (h1e 22 -> MATCH: the delay tunable read as
// MATCH_VOLATILE in `K + left`, the documented exception; a volatile read of `left` in the compare also matches, in
// the sum it scores 6; plain forms tried by h1e: `due = K; due += left` 42, `C - left > K` 28, a reference to K 22.
// History, f5b 39 -> 22: the traffic car's matrix pointer is a local named BEFORE the DetectCrashNearMiss call and read again after it (the argument temps then take the game's
// ECX box / EAX m). Left: only `K + left` (game `movss xmm0,[K]; addss xmm0,[ebx]`, ours reuses the compare's xmm0);
// f5b tried: the second read as P_(0x440 + i*4) (59), a by-value CrashTimeSet(left) helper or `float t = left` for
// the compare (42 each: still shared, and the boost tail changes). f16a: `left + K` no change; the second read as
// `P_(float, 0x440 + i * 4)` 42 with the load STILL shared, so it is not the spelling of the access: something
// in the game's source stops VC reusing the compared value (no instruction sits between the two reads).
// esc444 from 434: CrashLengthOf out-of-line wrapper,
// MvpInlineBoost __forceinline with its own `add` local (boost keeps its slot), MvpModePaysBoost as nested ifs, one
// `int i` for loops 1 and 3 (the game's slot), the near-list count re-read each pass, the matrix re-read after the
// call. Left: `K + left` re-loads K and adds [ebx] in the game (ours reuses left in xmm0; `!(left < 0)`, direct
// P_ access, a box local all worse), traffic call loads box into ECX/m into EAX in the game (swapped in ours).
// progress=EAX)
// f18a (22, nothing moved; 30 forms): the load is unshared only when one of the two reads goes through an explicit
// walking pointer (`float *left = &P_(0x440); .. left++`) and the other through the index: the game's
// `movss xmm0,[K]; addss xmm0,[reg]` appears, but the walker stays a second induction register (EDI) beside EBX (57;
// every access through the walker 127). Every other spelling of either read ((unsigned)i, (&P_(0x458))[i - 6], an
// int-cast address, `i << 2`, pointer / reference / member / (p, i) helpers, a ternary) still shares the load and
// scores 42, because ANY change of this condition also flips MvpInlineBoost's tail to load-then-add (the 22 form's
// tail agreement is fragile; bar-pointer tail 31, `add + field` sums 22-27, none stable under the other change).
// f38z (22, nothing moved): `left >= 0.0` (double literal) compiles to x87 `fld [ebx]; fcompi` and also flips the
// boost tail (55); the game's tail is `movaps xmm1,xmm0; addss xmm0,[+0x104]; comiss; addss xmm1,[+0x108]`.
// Above 70 mph: crashed rivals (not ours) and crashed traffic near our slot are tested with DetectCrashNearMiss;
// one we were near and have left for 1 s is a crash escape: count +0x434, boost 120 (inlined Add), the award
// (ScoreCrashEscapeAward 0x199AB0). +0x438[i] near last frame, +0x440[i] left time, +0x458[i] last escape,
// +0x470[i] kind (0xC rival, else the flow car's +0x2420), +0x488[i] height above us.
void DetectAndScoreCrashEscape(char *p)
{
    char *own = P_(char *, 0xC8);
    float mph = MvpMph(*(float *)(own + 0x64));
    int slot = *(signed char *)(own + 0x19BC);
    int n = g_scoreRacerCount73A19C;
    char crashedByUs[8], isNear[8];
    for (int i = 0; i < n; i++)
        crashedByUs[i] = isNear[i] = 0;
    if (g_score3F73E0 > mph) {
        for (int i = 0; i < g_scoreRacerCount73A19C; i++) {
            p[0x438 + i] = 0;
            P_(float, 0x440 + i * 4) = -1.0f;
        }
        return;
    }
    int i;
    for (i = 0; i < g_scoreRacerCount73A19C; i++) {
        char *car = *(char **)(g_mvpSlotCars64B380 + i * 0x30 + 0xC);
        int idx = *(signed char *)(car + 0x218);
        char *racer = ((char **)g_racerSlots73A1A8)[i];
        if (idx == -1 || racer == P_(char *, 0xC8) || !racer[0x18FA])
            continue;
        if (*(char **)(racer + 0x15DC) == P_(char *, 0xC8)) {
            crashedByUs[idx] = 1;
            continue;
        }
        if (!(P_(float, 0xC) > P_(float, 0x458 + idx * 4) + g_score3F73DC))
            continue;
        isNear[idx] = DetectCrashNearMiss(p, idx, (const CMatrix *)(racer + 0x10),*(char **)(racer + 0x50) + 0xE80);
        if (!isNear[idx])
            continue;
        own = P_(char *, 0xC8);
        float dy = *(float *)(racer + 0x44) - *(float *)(own + 0x44);
        float d = CrashLengthOf(Vec4Sub(*(const CVec4 *)(racer + 0x40), *(const CVec4 *)(own + 0x40)));
        if (3.0f > d && dy > 1.0f && 15.0f > dy) {
            P_(float, 0x488 + idx * 4) = dy;
            P_(int, 0x470 + idx * 4) = 0xC;
        }
    }
    for (int k = 0; k < g_mvpProx64B310[0x60 + slot]; k++) {
        char *tc = g_mvpFlowCars731E90[g_mvpProx64B310[slot * 16 + k]];
        int idx = *(signed char *)(tc + 0x218);
        if (idx == -1 || !(P_(float, 0xC) > P_(float, 0x458 + idx * 4) + g_score3F73DC))
            continue;
        const CMatrix *m = *(const CMatrix **)(tc + 0x204);    // named before the call: box in ECX, m in EAX (f5b)
        isNear[idx] = DetectCrashNearMiss(p, idx, m, *(char **)(tc + 0x13A0) + 0xE80);
        if (!isNear[idx])
            continue;
        m = *(const CMatrix **)(tc + 0x204);                    // the game reads the pointer again after the call
        own = P_(char *, 0xC8);
        float dy = m->row[3].y - *(float *)(own + 0x44);
        float d = Vec4Sub(m->row[3], *(const CVec4 *)(own + 0x40)).Length();
        if (3.0f > d && dy > 1.0f && 15.0f > dy) {
            P_(float, 0x488 + idx * 4) = dy;
            P_(int, 0x470 + idx * 4) = *(int *)(tc + 0x2420);
        }
    }
    for (i = 0; i < g_scoreRacerCount73A19C; i++) {
        float &left = P_(float, 0x440 + i * 4);
        if (crashedByUs[i]) {
            left = -1.0f;
            P_(float, 0x458 + i * 4) = P_(float, 0xC);
        } else {
            if (p[0x438 + i] && !isNear[i])
                left = P_(float, 0xC);
            // MATCH_VOLATILE: only form found that loads the tunable first and adds `left` from memory again
            // (rule M5, as FxTrackAir 0x17B980); every plain spelling reuses the compared value (list above).
            if (left >= 0.0f && P_(float, 0xC) > *(MATCH_VOLATILE float *)&g_score3F73D8 + left) {
                left = -1.0f;
                P_(float, 0x458 + i * 4) = P_(float, 0xC);
                P_(int, 0x434)++;
                MvpInlineBoost(p, g_score3F73E4);
                ScoreCrashEscapeAward((CScoreCombo *)(p + 0x124), i);
                P_(int, 0x470 + i * 4) = 0;
                P_(float, 0x488 + i * 4) = -1.0f;
                P_(float, 0x4A0 + i * 4) = -1.0f;
            }
        }
        p[0x438 + i] = isNear[i];
    }
}

// esc66 (esc44 wrappers): called straight from ScoreUpdate's aligned body, these subtrees lost their register
// params in the final link: CrashBreakersLeft 0x17E030 (ESI) -> BreakerPlayedCount 0x17DEB0 (EBX), and through
// Retire 0x18E050 / ScoreGateCheckA 0x194550 BreakerScale 0x17DCA0 (EDX) (tools/ebxhunt.py).
static __forceinline int ScoreBreakersLeft(int slot)
{
    return CrashBreakersLeft(slot, &g_breakerState);
}
static __forceinline void ScoreRetire(CRacer *racer, int how)
{
    racer->Retire(how);
}
static __forceinline void ScoreGateA(CRaceProgress *s)
{
    ScoreGateCheckA(s);
}

// esc683: CVehicle::Func_119C90 through an inline candidate. ScoreUpdate has a realigned frame; its direct call
// (Func_119C90 reaches CSfxPlayer) took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan
// depth 3). esc568's rule.
static __forceinline void ScoreCarCue(CVehicle *car)
{
    car->Func_119C90();
}

#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))
// CScoreCombo::Post for the air award, expanded in place: like PostHere below, with the "counts score" bit alone, and
// the award's level stored behind it.
static __forceinline void PostAir(CScoreCombo *combo, int msg, int points, bool force, const signed char &level)
{
    if (g_game.IsShowingReplay())
        return;
    if (combo->m_award > msg) {
        if (RawAt<CB3GameMode *>(g_session, 0x1B8)->ScoreFlags() & 1)      // m17s: g_game.current's dword, under ScoreUpdate's name
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_11 = force;
        if (!RAWF(char, combo->m_racer, 0x18FA) || force) {    // RacerNoAwards
            if (!(RawAt<CB3GameMode *>(g_session, 0x1B8)->ScoreFlags() & 1))
                points = 0;
            combo->m_award = msg;
            combo->m_awardValue = Max(points, combo->m_awardValue);
            combo->m_awardTime = RAWF(float, combo->m_racer, 0x10DC);
            combo->m_showAward = true;
            RAWF(int, combo, 0x13C) = level;
        }
    }
}
#undef RAWF

// FUNCTION: 0x001935f0 ?ScoreUpdate@@ (MATCH since m17s, 3 -> 0: the clear loop walked by hand with the walker renamed at the bottom test, one name
// for g_game.current / g_session in PostAir; history: m15r unchanged, 40 forms: 0x194A80's block copies of `p` in nine places, alone and in pairs, turn
// the sums at +0x3F8 and +0x73E (9, 24) but never the lea; m8r unchanged, ~30 forms: dead vector and loop forms 3, equal arms 7-306; m4b unchanged, 19 forms: 3-78;m2b unchanged, 10 forms (3-9); i8a 41 -> 3, ~900 forms: a dead conditional keeps the test in EBX (so -1 is
// not hoisted there), the ids are cleared as eight 0xFF bytes, i7a's dead test is gone. Left: `lea esi,[eax+edx]` in the
// reset loop, ours [edx+eax] (~500 loop forms). i7a 92 -> 41: a dead test on the tailgated racer's pointer lets the reset block be plain stores; left: our -1 lives in EBX across the function, the game's in EAX for two stores; i3a 96 -> 92, ~480 climbed forms of the reset block: the three clears through a
// stepped pointer, +0x5B4 read once; 90 with a volatile read of g_frameTime, not used. h15a 96 unchanged, ~70 forms of the reset block (the only part left): an 8-step byte loop
// of 0xFF over +0x3E8 gives the game's `or eax,-1` and two dword stores, but the int zero is then hoisted into EBX (190); memset 108,
// __int64 124. h11a 101 -> 96: the air-time tracker through ThresholdUpdateInl; 80 forms of
// the reset block (ids as int / __int64 / char loop, clears as loop / bytes, statement order) no lower; h9a: 81 with a `char **` to racer + 0x2440 used for the mode test only, not
// kept: the test itself gets worse and the two extra bytes only realign the jump targets; both uses through it 101, a named car
// 117, +0x3C8..+0x3CA as three stores 130; h6a 226 -> 101: g_worldTime and g_scoreRacerCount73A188 escaped in the
// driver (the game reloads them after pointer stores; g_worldTime alone 210 = the whole-program score), the split cursors
// through an int pointer (165 without), the flow index re-read from progress+0xC8 (237 with the `racer` local), +0xC cleared
// before +0x44 (134 the other way round), +0x3C8..+0x3CA cleared in a loop (129 as three stores: every EAX/ECX/EDX choice after
// it rotates). Left: -1 is kept in EBX from +0x3B5 (game: `or eax,-1` at the two stores, immediates for +0x5B4); as an 8-byte
// 0xFF loop or memset the stores agree but the zero then moves to EBX (109-131); the three byte clears (ours a word and a
// byte); the load order of g_frameTime and +0x3AC (both source orders the same).
// Earlier: h4e 341 -> 226: the countdown test as one `(..) || (..)` with the
// not-started arm as its else (282), the gate test as `2DC >= 2E0`, the quarter count computed at both uses (239), the
// air award through PostAir and +0x2D6 stored from the tested byte (226). Left: -1 lives in EBX (game: `or eax,-1`
// after the takedown call and immediates for +0x5B4; an __int64 -1 or memset of +0x3E8 does not help), `old` and the
// racer count are not kept in EBX / ECX, two g_worldTime loads are scheduled above the +0x179C store, and the loads of
// g_frameTime and +0x3AC are swapped (both source orders 226). Earlier: 341 (w7c, was 391; w6d 721): w7c: the harness stand-in Func_1204C0 (score.fold.cpp) now has the game's convention (this=EAX, aligned frame: the old `this + (int)(t*t)` form homed it in ECX, conv verdict "differs"), the air points through MvpScorePoints (`add [edi+0xb8],eax` as in the game), `P_(0x3AC) + g_frameTime` operand order, the countdown's `kind && A0` arms swapped and `!(x >= 0.0f)` for the NaN-taking `jb` (game `comiss x,[0]; jb`), case 2's gate test as `2E0 >= 2DC + 1` (permuter; flips the jl/jge polarity: 356 -> 341, equivalent for ints). Not reproduced: the game's three separate StartLap calls (cross-jump merges ours; the game's esi copy is hoisted above case 2's test) and ns laid out after GO (ours: ns first; the permuter reached 296 only with a semantic change, [179c]=1 moved into the Reset block and `now` not re-read: rejected); `or ebx,-1` hoisted for the 3E8/3EC/5B4 stores (game: `or eax,-1` after the CalcTakedowns call, cmp/store 5B4 with immediates: unsigned compare / chain assign / local `none`: no change); `mov [2d6],al` vs imm (p[0x2D6] = p[0x11E] folds to imm). w6d: MVP draft from the disassembly, harness-visible (p566); progress=EAX. w6d: the racer's 0x19D0 zero is one CVec4 store (movaps), `d.Length()` and `CVec4::Dot` for the distance and the facing test (the game uses the inline SSE forms), the air tracking is `if (!p[0x11E]) {p[0x2D6] = 0;} else {..}` (the air block sits behind the else arm), `bool kind = ReplayType() == 2` (sete/test). Left: the game hoists `mov esi,edi` (progress for the three StartLap/GateCheck calls) above the case-2 branch and keeps two separate StartLap calls, ours cross-jumps them into one at the end (every later jump target is 0x15 bytes off); frame 0x14 vs 0x24 (ours keeps `d` 16 bytes higher); ebx holds -1 here for the 0x3E8/0x3EC/0x5B4 stores, the game uses eax and an immediate; the near-miss/crash-escape hunks in the else branch are untouched)
void ScoreUpdate(CRaceProgress *progress)
{
    char *p = (char *)progress;
    bool canRetire = true;
    ScoreComboUpdate((CScoreCombo *)(p + 0x124));
    P_(CVec4, 0x2B0) = *(CVec4 *)(P_(char *, 0xC8) + 0x40);   // the racer's position this frame
    if (0.0f > P_(float, 0x2D0))
        canRetire = false;
    if (*(int *)(P_(char *, 0xC8) + 0x1920) == 2)
        canRetire = false;
    if (g_game.IsShowingReplay()) {
        char *obj = *(char **)(g_racerSlotObjs64B38C + *(signed char *)(P_(char *, 0xC8) + 0x19BC) * 0x30);
        if (obj[0x210])
            canRetire = false;
    }
    switch (P_(int, 0x27C)) {
    case 0: {                                           // grid: the countdown
        bool kind = ScoreMode()->ReplayType() == 2;
        float now = g_worldTime;
        if ((kind && p[0xA0] && P_(float, 0x280) >= 0.0f && 3.0f >= P_(float, 0x280) - now)
            || ((!kind || !p[0xA0]) && P_(float, 0x280) >= 0.0f)) {
            if (*(int *)(P_(char *, 0xC8) + 0x179C) == 0) {
                char *obj = *(char **)(g_racerSlotObjs64B38C + *(signed char *)(P_(char *, 0xC8) + 0x19BC) * 0x30);
                ((CVehicle *)obj)->Func_1204C0(g_scoreStartArg60E5CC);
                char *racer = P_(char *, 0xC8);
                if (*(int *)(racer + 0x1920) == 0 && racer[0x27D8] != 1) {
                    racer[0x27D8] = 1;
                    ((CVec4 *)(racer + 0x19D0))->v = _mm_setzero_ps();
                    ((CAIPlanner *)(racer + 0x1A00))->Reset();
                }
                *(int *)(P_(char *, 0xC8) + 0x179C) = 1;
                now = g_worldTime;
            }
            float t;
            if (now > P_(float, 0x280)) {               // the start time has passed: GO
                char *racer = P_(char *, 0xC8);
                if (*(int *)(racer + 0x1920) == 0) {
                    if (racer[0x27D8]) {
                        racer[0x27D8] = 0;
                        *(float *)(*(char **)(racer + 0x2440) + 0x1534) = 1.0f;
                        if (*(int *)(*(char **)(racer + 0x2440) + 0x1524) == 4)
                            *(int *)(*(char **)(racer + 0x2440) + 0x1524) = 0;
                    }
                    ((CMvpScoreFlow *)(g_scorePlayerFlows4CFB20 + *(int *)(P_(char *, 0xC8) + 0x27D0) * 0xC50))->Notify(0x11, 0);
                    now = g_worldTime;
                }
                t = now - P_(float, 0x280);
                P_(int, 0x27C) = 2;
            } else {
                if (1.4f >= P_(float, 0x280) - now)
                    HudSetAllStates(&g_hudManager);
                P_(int, 0x44) = *(short *)p;
                t = 0.0f;
            }
            P_(float, 0xC) = t;
            if (P_(float, 0x28C) == -1.0f)
                ProgressStartLap(progress);
        } else {
            P_(char *, 0xC8)[0x18F8] = 0;
            P_(float, 0xC) = 0.0f;
            P_(int, 0x44) = *(short *)p;
        }
        break;
    }
    case 1:                                             // rolling start
        if (P_(float, 0x280) >= 0.0f && g_worldTime > P_(float, 0x280)) {
            if (*(int *)(P_(char *, 0xC8) + 0x179C) == 0)
                *(int *)(P_(char *, 0xC8) + 0x179C) = 1;
            P_(float, 0xC) = g_worldTime - P_(float, 0x280);
            P_(int, 0x27C) = 2;
            ProgressStartLap(progress);
        } else {
            HudSetAllStates(&g_hudManager);
            P_(int, 0x44) = *(short *)p;
            P_(float, 0xC) = 0.0f;
        }
        break;
    case 2:                                             // racing
        P_(float, 0xC) = g_worldTime - P_(float, 0x280);
        P_(float, 0x2C8) = P_(float, 0xC) - P_(float, 0x2CC);
        if (P_(float, 0x28C) == -1.0f)
            ProgressStartLap(progress);
        else if (P_(int, 0x2DC) >= P_(int, 0x2E0))
            ScoreGateA(progress);
        else
            ScoreGateCheckB(progress);
        break;
    default:
        ((CBoostBar *)(p + 0xCC))->Update((CRacer *)P_(char *, 0xC8));
        return;
    }
    if (canRetire && P_(float, 0xC) >= P_(float, 0x2D0) && P_(int, 8) == 0)
        ScoreRetire((CRacer *)P_(char *, 0xC8), 2);

    char *racer = P_(char *, 0xC8);
    // i8a: canRetire decides nothing here (both arms are the same value, no instruction is left), but it keeps the flag's EBX
    // busy up to this test, so neither the reset block's 0 nor its -1 is hoisted into EBX (190 -> 3).
    if ((canRetire ? *(int *)(racer + 0x179C) : *(int *)(racer + 0x179C)) != 0) {
        CVec4 d = Vec4Sub(P_(CVec4, 0x2B0), P_(CVec4, 0x2A0));  // moved this frame
        if (racer[0x18FA] || racer[0x18FB]) {
            CalculateScoreForTakedowns(progress);
            for (int k = 0; k < 8; k++)                 // the ids of the eight near-miss cars, one byte each
                p[0x3E8 + k] = (char)0xFF;
            P_(int, 0x3D0) = 0;
            P_(int, 0x590) = 0;
            p[0x3C8] = 0;                               // the air / oncoming / drift trackers' flags
            p[0x3C9] = 0;
            p[0x3CA] = 0;
            p[0x5B8] = 0;
            int who = P_(int, 0x5B4);
            if (who != -1) {
                char *was = *(char **)(g_racerSlots73A1A8 + who * 4);
                was[0x1688] = 0;
                P_(int, 0x5B4) = -1;
            }
#if defined(_M_IX86) && _MSC_VER < 1400
            // matching (m17s): the clear loop walked by hand, the counter formed from the walker under a second name (equal arms) at the
            // bottom test: `lea esi,[eax+edx]` as in the game. Same as the loop below.
            if (g_scoreRacerCount73A19C > 0) {
                char *gone = p + 0x55E;
                float *time = &P_(float, 0x528);
                int back = -0x55E - (int)p;         // walker + back = the racer's number
                do {
                    gone[0x438 - 0x55E] = 0;
                    time[(0x440 - 0x528) / 4] = -1.0f;
                    *time = 0.0f;
                    *gone = 0;
                    gone[0x558 - 0x55E] = 0;
                    time++;
                    gone++;
                    char *at = gone ? gone : gone;
                    if ((int)at + back >= g_scoreRacerCount73A19C)
                        break;
                } while (true);
            }
#else
            for (int i = 0; i < g_scoreRacerCount73A19C; i++) {
                p[0x438 + i] = 0;
                P_(float, 0x440 + i * 4) = -1.0f;
                P_(float, 0x528 + i * 4) = 0.0f;
                p[0x55E + i] = 0;
                p[0x558 + i] = 0;
            }
#endif
            ScoreTrackerClose(p + 0x358);
            ScoreTrackerClose(p + 0x374);
            ScoreTrackerClose(p + 0x390);
            ScoreTrackerClose(p + 0x564);
            ScoreTrackerClose(p + 0x598);
            ScoreTrackerClose(p + 0x5C4);
            ScoreTrackerClose(p + 0x418);
        } else {
            float len = d.Length();
            P_(float, 0x288) += len;
            DetectNonSlamTakedowns(p);                     // 0x194A80 (mvploop56)
            DetectAndScoreNearMiss(p);                          // 0x194EE0
            DetectAndScoreCrashEscape(p);                       // 0x195490 (mvploop56)
            DetectAndScoreTailgating(progress);                 // 0x1959A0
            ScoreWindowAwards(progress);
            Func_197260(progress);
            ScorePositionAwards(progress);
            CalculateScoreForAir(progress, len);
            CalculateScoreForOncoming(progress, len);
            CalculateScoreForDrift(progress, len);
            CalculateScoreForTakedowns(progress);
            // esc630: the tunable "Prop Hit Chain time" (addss [0x3F741C] at 0x193A5B), was the literal 2.0f
            if (P_(float, 0xC) > P_(float, 0x58C) + g_score3F741C)
                P_(int, 0x590) = 0;
        }
        racer = P_(char *, 0xC8);
        if (!racer[0x18FB])
            P_(float, 0x10) = d.Length() + P_(float, 0x10); // distance driven
        p[0x2C0] = 0;
        if (*(int *)(racer + 0x18C4)) {
            const CVec4 *a = (const CVec4 *)(racer + 0x18E0), *b = (const CVec4 *)(racer + 0x30);
            if (-0.7f > a->Dot(*b))                                   // 0x39B264: facing backwards
                p[0x2C0] = 1;
            int pos = *(int *)(racer + 0x18D0);
            if (pos >= 0 && g_scoreRacerCount73A188 > 0) {
                int *split = &P_(int, 0x344);               // the split cursors, as in Prepare
                int old = split[0];
                split[2] = pos;
                split[1] = *(int *)(racer + 0x18CC);
                if (old > g_scoreRacerCount73A188 * 3 / 4 + 1) {
                    if (P_(int, 0x34C) < g_scoreRacerCount73A188 / 4 + 1)
                        P_(int, 0x350)++;
                } else if (old < g_scoreRacerCount73A188 / 4 + 1 && P_(int, 0x34C) > g_scoreRacerCount73A188 * 3 / 4 + 1) {
                    P_(int, 0x350)--;
                }
                P_(int, 0x344) = P_(int, 0x34C);
            }
        }
    }
    ((CBoostBar *)(p + 0xCC))->Update((CRacer *)racer);

    bool trackAir = false;
    char inAir = p[0x11E];
    if (!inAir) {
        p[0x2D6] = inAir;
    } else {
        char *obj = *(char **)(g_racerSlotObjs64B38C + *(signed char *)(P_(char *, 0xC8) + 0x19BC) * 0x30);
        if (*(float *)(obj + 0xBC) * g_k38994C > 120.0f) {            // faster than 120 mph
            // h11a: the air-time tracker through ThresholdUpdate's inline copy (101 -> 95)
            // MATCH_VOLATILE: the game loads the frame time first, as in 0x1959A0; every plain form loads +0x3AC first
            ThresholdUpdateInl((CThresholdTracker *)(p + 0x3AC), *(MATCH_VOLATILE float *)&g_frameTime + P_(float, 0x3AC));
            p[0x3BC] = 1;
            trackAir = true;
        }
    }
    if (!trackAir) {
        if (!P_(char *, 0xC8)[0x18FA] && g_session && RawAt<char *>(g_session, 0x1B8) == g_scoreMode4D4B8C &&
            p[0x3BC] && (signed char)p[0x3BD] >= 0) {
            int pts = g_scoreAirPoints3A4A00[(signed char)p[0x3BD]];
            MvpScorePoints(p, pts);
            pts = g_scoreAirPoints3A4A00[(signed char)p[0x3BD]];
            PostAir((CScoreCombo *)(p + 0x124), 0x75, pts, false, P_(signed char, 0x3BD));
        }
        P_(int, 0x3B4) = P_(int, 0x3AC);
        p[0x3BE] = p[0x3BD];
        P_(int, 0x3B0) = *(int *)(*(char **)(p + 0x3C4) + 0xC);
        P_(float, 0x3AC) = 0.0f;
        p[0x3BC] = 0;
        p[0x3BD] = (char)0xFF;
    }
    for (int i = 0; i < g_scoreRacerCount73A19C; i++) {
        p[0x558 + i] = p[0x55E + i];
        p[0x55E + i] = 0;
    }
    P_(CVec4, 0x2A0) = P_(CVec4, 0x2B0);
    if (g_session && RawAt<CMvpScoreMode *>(g_session, 0x1B8)) {
        CMvpScoreMode *m = RawAt<CMvpScoreMode *>(g_session, 0x1B8);
        if (m->ModeKind() == 6 || m->ReplayType() == 3 || m->ReplayType() == 4 || m->ReplayType() == 5) {
            racer = P_(char *, 0xC8);
            if (ScoreBreakersLeft(*(signed char *)(racer + 0x19BC)) <= 0 && !p[0x3CB]) {
                racer = P_(char *, 0xC8);
                if (*(int *)(racer + 0x1920) == 0 && racer[0x18FA]) {
                    int idx = *(int *)(racer + 0x27D0);
                    CVehicle *car = idx < g_scoreNumPlayers731F90
                                  ? (CVehicle *)(g_scorePlayerCars667E90 + idx * 0x4AD0) : 0;
                    ScoreCarCue(car);
                    p[0x3CB] = 1;
                }
            }
        }
    }
}
#undef P_

// mvploop49: the lap-completion event (the trap kept LAP at 1/3 after the line; the race never ended)
#include "core/maths.h"
extern float g_lapAwardBoostA;          // 0x003F7424 (120.0) boost of the lap award at +0x2D4
extern int   g_lapAwardPointsA;         // 0x003F7468 (500)
extern float g_lapAwardBoostB;          // 0x003F7428 (240.0) boost of the lap award at +0x2D6
extern int   g_lapAwardPointsB;         // 0x003F747C (1000)
extern int   g_lapLeadPoints;           // 0x003F7484 (250) leading at the end of a lap (message 0x76)
#define g_mode4D4BD8 IN_OBJECT(g_game, 0x2da38, CB3GameMode *)  // 0x004D4BD8 the single race's second rules object

// One lap award: a boost, points when the mode scores, and the best-award message id kept at +0x254..+0x25C.
// esc246 (ddc): the message goes through the combo's Post (inlined), message ids 0x77/0x78 (game: mov edi,0x77 at
// 0x19472C, mov edi,0x78 at 0x194845).
static __forceinline void LapAward(CRaceProgress *p, float boost, const int *points, int msg)
{
    p->boostBar.Add(boost);
    int v = *points;
    if (g_game.current->mode->ScoreFlags() & 1) {
        int pts = (int)(float)v;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB8) += pts;
    }
    ((CScoreCombo *)((char *)p + 0x124))->Post(msg, *points, 1, false);
}

// FUNCTION: 0x00194600 ?ScoreLapEvent@@
// esc246 (ddc body): lap read in each arm, the medal loop as a do/while down a threshold pointer, the racer
// pointer taken inside the finish test; LapAward posts through the combo (ids 0x77/0x78).
// Called by ScoreGateCheckA when the racer crosses the lap gate: records the lap time and the best lap, the
// lap's medal (thresholds at +0x7C), the two lap awards, advances the lap; at the last lap retires the racer
// (finish), otherwise a leader on a multi-racer race gets message 0x76. Clears the split counters.
void __stdcall ScoreLapEvent(CRaceProgress *p)
{
    RawAt<int>(p, 0x1C + p->lap * 4) = RawAt<int>(p, 0x2C8);
    RawAt<int>(p, 0x318 + p->lap * 4) = RawAt<int>(p, 0x338);
    RawAt<float>(p, 0x2CC) = p->time;
    int lap;
    if (RawAt<bool>(p, 0x2C1)) {
        lap = p->lap;
        if (lap == RawAt<int>(p, 0x40))
            RawAt<int>(p, 0x40) = -1;
    } else {
        lap = p->lap;
        RawAt<int>(p, 0x18)++;
        if (lap == 0) {
            RawAt<float>(p, 0x3C) = RawAt<float>(p, 0x1C);
            RawAt<int>(p, 0x40) = lap;
        }
    }
    if (RawAt<float>(p, 0x3C) > RawAt<float>(p, 0x1C + lap * 4)) {
        RawAt<float>(p, 0x3C) = RawAt<float>(p, 0x1C + lap * 4);
        RawAt<int>(p, 0x40) = lap;
    }
    const float *medals = RawAt<const float *>(p, 0x7C);
    if (medals) {
        float t = TruncateTimeToHundredths(RawAt<float>(p, 0x2C8));
        int tier = 3;
        const float *threshold = medals + 3;
        do {
            threshold--;
            tier--;
            if (*threshold >= t) {
                int cur = RawAt<int>(p, 0x70);
                if (tier > cur || cur == 4) {
                    RawAt<int>(p, 0x70) = tier;
                    break;
                }
            }
        } while (tier != 0);
    }
    if (RawAt<bool>(p, 0x2D4)) {
        RawAt<bool>(p, 0x2D5) = true;
        LapAward(p, g_lapAwardBoostA, &g_lapAwardPointsA, 0x77);
    } else
        RawAt<bool>(p, 0x2D5) = false;
    if (RawAt<bool>(p, 0x2D6)) {
        RawAt<bool>(p, 0x2D7) = true;
        LapAward(p, g_lapAwardBoostB, &g_lapAwardPointsB, 0x78);
    } else
        RawAt<bool>(p, 0x2D7) = false;

    int n = ++p->lap;
    if (p->numLaps > 0 && n >= p->numLaps) {
        if (!(g_game.IsShowingReplay() && ((char *)RacerOf(p))[0x18FA])
            && !(g_game.current && g_game.current->mode == &g_mode4D4BD8)
            && RawAt<int>(RacerOf(p), 0x1920) != 2) {
            CRacer *racer = (CRacer *)RacerOf(p);
            if (RawAt<bool>(racer, 0x1171)) {
                if (RawAt<int>(p, 8) == 0 && g_raceState.pointToPoint)
                    racer->Retire(4);
            } else if (RawAt<int>(p, 8) == 0)
                racer->Retire(1);
        }
    } else if (p->rank == 1 && g_raceState.numRacers > 1 && g_game.current && g_game.current->mode
               && !g_game.current->mode->Slot44() && !g_fe_5A3759) {
        int v = g_lapLeadPoints;
        if (g_game.current->mode->ScoreFlags()) {
            int pts = (int)(float)v;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB8) += pts;
        }
        ((CScoreCombo *)((char *)p + 0x124))->Post(0x76, g_lapLeadPoints, -1, false);
        RawAt<float>(p, 0x2D8) = p->time;
    }
    if (p->lap >= 8) {
        p->lap = 0;
        RawAt<bool>(p, 0x2C1) = true;
    }
    RawAt<int>(p, 0x338) = 0;
    RawAt<int>(p, 0x2DC) = 0;
    RawAt<bool>(p, 0x2D4) = true;
    if (RawAt<bool>(p, 0x11E))
        RawAt<bool>(p, 0x2D6) = true;
    g_game.current->mode->V26((CRacer *)RacerOf(p));
}

// esc479: SlamImpl is built everywhere now (was `B3_MVP || B3_FINAL_DRAFTS`: p555/esc58/esc64/esc471 found it cost
// Func_197BE0 0x197BE0 and RegisterNetworkSlam 0x197680 because `other`, not `mine`, took its EAX param).
#include "ai/aituning.h"
// The HUD message slot of a player's flow object (g_playerFlows, stride 0xC50; vtable slot 3, two stack args).
struct CSlamFlowView
{
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void ShowSlam(int kind, const void *sideByte); // slot 3: 1/2 = slammed / got slammed (network flag),
                                                         // 4/3 = the same with the hit-side byte (car+0x153C)
};
extern float g_slamBoostSeconds;        // 0x003F73EC (.data, 360): added to the slam counters' totals
extern int   g_slamPoints[4];           // 0x003F7448 (.data, 20 x4): combo points by meeting kind (Func_197F90)
extern int   g_slamPointsWeak[4];       // 0x003F7458 (.data, 30 x4): the same for a "weak" victim
// g_tradePointsBonus 0x3F7444 (added when the attacker's flag +0x11EE is set) and the AI headlight-flash
// patterns g_flashPatterns 0x3A2638 / g_nextFlashPattern 0x4A1E24 are declared above.

static inline char *SlotRacer(CSlotCar *c) { return RawAt<char *>(c, 0x13F4); }
// The flow object of a player index, formed inside each arm (the game computes imul + the folded array address
// per arm, after the `flag` test; a shared `flow` local computed the address before the test).
static __forceinline CSlamFlowView *FlowOf(int i) { return (CSlamFlowView *)&g_playerFlows[i]; }

// The HUD message and sound cue of one human player's racer (w50d: the game copies the racer pointer for the
// +0x1920 / +0x27D0 reads of the attacker's block, as an inlined helper's parameter does).
static __forceinline void SlamAnnounce(CSlotCar *who, int kindFlag, int kindSide, const CVec4 &pos, CSlotCar *mine,
                                       CSlotCar *other, bool flag)
{
    if (RawAt<int>(SlotRacer(who), 0x1920) == 0) {
        if (flag) {
            FlowOf(RawAt<int>(SlotRacer(who), 0x27D0))->ShowSlam(kindFlag, 0);
            g_sfx.Func_140480(pos, (CCarEntity *)mine, (CCarEntity *)other);
        } else {
            FlowOf(RawAt<int>(SlotRacer(who), 0x27D0))->ShowSlam(kindSide, (char *)other + 0x153C);
            g_sfx.Func_140610(pos, (CCarEntity *)mine, (CCarEntity *)other);
        }
    }
}

// FUNCTION: 0x001989a0 SlamImpl (f42j 8 -> MATCH: the victim's race time (pM + 0xC) is a float local read through the tally pointer ahead of the tally stores; through pM it is not forwarded past the struct-pointer stores and travels in XMM (56), as an int local 46. History, f42g 39 -> 8: (1) the victim's tally (+0x4C0 count, total, time, flag) written through one `SSlamTally *` (39 -> 30: the count store stays ahead of the time store and the +0x11C test); (2) the rO group as locals read before the first store (`given`, `total = +0x1588 + pts`, `when = +0x10DC`, then the four stores: 30 -> 8; the game loads all three, then stores). Left: one moved row, the game loads pM+0xC before the `addss +0x4C4`, ours right before its store. Tried for that: a float local for the time before or after a total local 56 (the time then goes through XMM and the later +0xC read for +0x5F0 changes), an int-bits local 46 (CSE'd with the later read), the time store before the total store 18, RawAt with locals 17, a total local or a `const float *` to +0xC 8 (same code); for (2): the tally-struct pointer on rO's +0x1588 group 38, an int pointer for +0x1174 30. Before, w50d 39 (was 186 after w49aj's real sfx bodies in the harness, 198 before; conv lines all SAME now): left = the rO group's stores sunk by the game (1174 / 1588 stores after the 10dc and flag loads, 11cc loaded before the 1588 store) and the pM group's order (game: load 4c0, 0xc; store 4c0; flag; stores 4c4 4c8 4cc; THEN the 0x11C test; ours hoists 4c8 and the test above the 4c0 store); tried there: `slams`/`segments` locals (no change / 106), 1588 before 1174 (52), swapped 4c8/4cc (47), 4c4/4c8 swapped (50), `+=` form for 4c4 (57), `boostLocked` bool (no change). Levers that landed: (1) the game's rO web is in EDI and pM in ESI because the game copies rO to EAX for the first announce block (`mov eax,edi`, 1 use instead of 3): the pos load goes through a RE-READ `SlotRacer(other)` and rO is declared AFTER it (esc672's pair of re-reads with the named local second): 186 -> 98, regs fixed; the two announce blocks are one __forceinline SlamAnnounce(who, kindFlag, kindSide, ..); (2) pM's count as `int slammed = ..4C0; ..4C0 = slammed + 1` (load/inc/store, no `inc [mem]`) with `4C4 = pts + 4C4` (pts in XMM0 as the game) 98 -> 78; (3) the cap as `float stored = 11D4 + fill; 11D4 = stored; if (stored > 11D0)` (the game compares before the second store, no movaps copy) 78 -> 43; (4) 16BC stored before 16C0 (the game loads mine's racer before the 16C0 store) 43 -> 39. Older history (w49af 198): the harness stand-ins Func_140480/140610 (score.drv.cpp) took car=EAX pos=EDX whatever the use order, 7 stand-in bodies tried; w49aj links the real C_vt_003AD188 bodies (harness/score/score.sfx.cpp). w25a 274 -> 196: the flow object formed per arm (FlowOf, `&g_playerFlows[i]` after the flag test: the game's imul + folded `[ecx+0x4CFB20]` vtable load; a shared `flow` local computed the address before the test) 274 -> 207; Func_197F90 args (other, mine) = game's EAX=mine ECX=other (206); `rMine` local for the victim's racer (the game spills it to [esp+0x18] after the call) 198; left: the harness stand-ins Func_140480/140610 take pos=EDX car=EAX where the game's are pos=EAX car=EDX (no statement order, read count, read after the call changed it; a deref of car makes it ECX or the stack), rO/pM in ESI/EDI swapped vs the game (game: pM ESI, rO EDI, mine EBX; pM defined first did not change it); esc479 398 -> 274: conv SAME with the right param in EAX, Func_140480/140610 stand-ins SAME; left: rO/pM in ESI/EDI swapped vs the game)
// History (the cost below is fixed by the esc479 rewrite):
// p574 (lab build/agent_p574/s, stand-in removed): visible, only Func_197BE0 is lost (48/73 vs 49; ScoreMarkMet stays MATCH).
// Cause: ours takes `other` (first declared) in EAX and `mine` on the stack ([ebp+0x10]); the game has mine=EAX copied
// to EBX, other/arg/flag on the stack. CONV_STACK(other/arg/flag) goes all-stack (4 args, caller pushes mine too).
// Also the callees are re-homed by the aligned body (R11): Func_140480/140610 pos=ECX car=EAX (game pos=EAX car=EDX),
// Func_197F90 likewise; static __forceinline wrappers (esc44) for the three calls did not restore them. The header
// declaration was (other, arg, flag, mine) then; esc226 made it (other, mine, arg, flag) (RegisterNetworkSlam MATCH).
// A slam by `other` (the attacker, slot 25 kinds 5/6 via Func_197BE0) on `mine` (the victim): each human player
// gets the HUD message and the sound cue (0x140480 when flag, else 0x140610 with the hit side). The attacker's
// combo gets kind 5 with points by how the cars met (more if the victim was weak: just hit, slow or flagged),
// its slam counters and boost (the bar's unit over its segment count, scaled by +0x11E4/+0x11E8 and the mode,
// capped at +0x11D0) grow; the victim's boost shrinks by the same unit. Each records the other and the time
// (+0x16BC/+0x16C0, read by the takedown detectors). An AI victim of a human gets angrier (+0x23E0) and may
// start a headlight flash (+0x1BBC..+0x1BC8, the pattern from g_flashPatterns).
// esc479: the game reads mine->racer (+0x13F4) afresh at each use (6 loads off EBX: 0x198A42, 0x198ABF, 0x198B28,
// 0x198C93, 0x198D61) and keeps only the attacker's racer and the victim's progress in locals; with a cached rM
// `other` was the hotter param and took EAX (the esc471 wrong-param-in-EAX finding).
bool SlamImpl(CSlotCar *other, CSlotCar *mine, int arg, bool flag)
{
    float s = *(float *)&arg;
    CVec4 pos;
    pos.v = RawAt<CVec4>(SlotRacer(other), 0x40).v;
    char *rO = SlotRacer(other);
    char *pM = SlotRacer(mine) + 0x10D0;
    SlamAnnounce(other, 1, 4, pos, mine, other, flag);
    SlamAnnounce(mine, 2, 3, pos, mine, other, flag);
    float pts = g_slamBoostSeconds;
    bool weak = false;
    if (RawAt<char>(SlotRacer(mine), 0x18FB) || RawAt<float>(pM, 0x340) + 3.0f > RawAt<float>(pM, 0xC)
        || 70.0f > RawAt<float>(mine, 0xBC) * g_k38994C)
        weak = true;
    // w25a behaviour fix: the game passes EAX=mine, ECX=other (0x198B1E..0x198B23), and Func_197F90 takes its
    // first declared parameter in ECX (b) and the second in EAX (a): so the call is (other, mine). esc479's
    // (mine, other) put the registers the wrong way round (the callee then measures the cars the other way).
    int kind = Func_197F90((CCarEntity *)other, (CCarEntity *)mine, MeetArg(arg));
    char *rMine = SlotRacer(mine);
    char *combo = rO + 0x11F4;
    RawAt<bool>(combo, 4) = weak;
    RawAt<int>(combo, 0) = kind;
    char bonus = RawAt<char>(RawAt<char *>(combo, 0x148), 0x11EE);
    RawAt<char>(combo, 5) = bonus;
    int points = weak ? g_slamPointsWeak[kind] : g_slamPoints[kind];
    if (bonus)
        points += g_tradePointsBonus;
    ScoreComboStep((CScoreCombo *)combo, 5, (CRacer *)rMine, points, -1);
    // f42g: the three values are read before the first store (30 -> 8: the game loads +0x1174, +0x1588 and
    // +0x10DC, then stores; `+= 1; += pts; = when` kept each load next to its store).
    int given = RawAt<int>(rO, 0x1174);
    float total = RawAt<float>(rO, 0x1588) + pts;
    float when = RawAt<float>(rO, 0x10DC);
    RawAt<int>(rO, 0x1174) = given + 1;
    RawAt<float>(rO, 0x1588) = total;
    RawAt<float>(rO, 0x158C) = when;
    RawAt<bool>(rO, 0x159C) = flag;
    float fill = g_boostBarSizes[0] / (float)(RawAt<int>(rO, 0x11CC) + 1);
    if (!g_game.IsShowingReplay()) {
        fill = (RawAt<float>(rO, 0x11E8) + RawAt<float>(rO, 0x11E4)) * fill;
        if (g_session) {
            CB3GameMode *mode = RawAt<CB3GameMode *>(g_session, 0x1B8);
            if (mode)
                fill = mode->GetBoostEarnScale() * fill;
        }
        RawAt<float>(rO, 0x11D8) += fill;
        float stored = RawAt<float>(rO, 0x11D4) + fill;
        RawAt<float>(rO, 0x11D4) = stored;
        if (stored > RawAt<float>(rO, 0x11D0))
            RawAt<float>(rO, 0x11D4) = RawAt<float>(rO, 0x11D0);
    }
    RawAt<int>(rO, 0x15A0) = kind;
    RawAt<char *>(rO, 0x16BC) = SlotRacer(mine);
    RawAt<float>(rO, 0x16C0) = RawAt<float>(rO, 0x10DC);
    // f42g: the victim's "slammed" tally written through one pointer (39 -> 30: the count store stays ahead of
    // the +0x4C8 store and the +0x11C test, as the game; with RawAt on pM c2 hoisted both above it).
    struct SSlamTally { int count; float total; float when; bool flag; };
    SSlamTally *tally = (SSlamTally *)(pM + 0x4C0);
    int slammed = tally->count;
    // f42j: the victim's race time (pM + 0xC) as a local read through the TALLY pointer, before the stores
    // (8 -> MATCH: the game loads it right after the count). Read through pM the local is a different alias
    // class from the tally stores, is not forwarded past them and travels in XMM (56).
    float raceTime = RawAt<float>(tally, 0xC - 0x4C0);
    tally->count = slammed + 1;
    tally->total = pts + tally->total;
    tally->when = raceTime;
    tally->flag = flag;
    if (!RawAt<char>(pM, 0x11C) && !RawAt<char>(pM, 0x11D)) {
        float unit = g_boostBarSizes[0] / (float)(RawAt<int>(pM, 0xFC) + 1);
        float v = RawAt<float>(pM, 0x104) - unit * RawAt<float>(pM, 0x114);
        RawAt<float>(pM, 0x104) = v;
        if (0.0f >= v) {
            RawAt<float>(pM, 0x104) = 0.0f;
            if (RawAt<char>(pM, 0x11E) && !RawAt<char>(pM, 0x121))
                RawAt<char>(pM, 0x11F) = 1;
        }
    }
    RawAt<int>(pM, 0x4D0) = kind;
    RawAt<char *>(pM, 0x5EC) = SlotRacer(other);
    RawAt<float>(pM, 0x5F0) = RawAt<float>(pM, 0xC);
    char *rM = SlotRacer(mine);
    if (RawAt<int>(rM, 0x1920) == 1 && RawAt<int>(SlotRacer(other), 0x1920) == 0) {
        float rage = RawAt<float>(rM, 0x23F0) * s + RawAt<float>(rM, 0x23E0);
        RawAt<float>(rM, 0x23E0) = rage;
        if (rage > RawAt<float>(rM, 0x23F4))
            RawAt<float>(rM, 0x23E0) = RawAt<float>(rM, 0x23F4);
        if (!RawAt<char>(rM, 0x1BC8) && !(RawAt<float>(rM, 0x1BBC) > 0.0f)) {
            if (!(0.1f > g_aiRandom.Float())) {
                unsigned line = g_flashPatterns[g_nextFlashPattern];   // the victim flashes its headlights
                g_nextFlashPattern = (g_nextFlashPattern + 1) & 0xF;
                float r = g_aiRandom.Float();
                RawAt<float>(rM, 0x1BC0) = 0.05f;
                RawAt<int>(rM, 0x1BC4) = line;
                RawAt<char>(rM, 0x1BC8) = 1;
                RawAt<float>(rM, 0x1BBC) = r * 2.5f + 0.5f;
            }
        }
    }
    char *rO2 = SlotRacer(other);
    if (RawAt<int>(rO2, 0x1920) == 0)
        RawAt<char>(rO2, 0x1B94) = 1;
    return true;
}
// (ScoreComboStep 0x19A050 below is harness-visible, p553)

// The combo tables ScoreComboStep reads (.rdata messages, .data points; indexed from Min(count, 2) + kind * 2,
// kind 2..4, so the bases sit before the first used entry).
extern const unsigned char g_comboRepeatMsg[];      // 0x003A4AF0 (repeat combo messages 0x65..0x68)
extern const unsigned char g_comboRepeatMsgSlam[];  // 0x003A4AFC (the same after a slam: 0x69..0x70)
extern int g_comboRepeatPoints[];                   // 0x003F75EC (20/30)
extern int g_comboRepeatPointsSlam[];               // 0x003F7614 (40/50/30)
#define COMBO_REPEAT(level, kind) ((level) + (kind) * 2 - 5)     // (b6x) level 1-2, kind 2-4: entry 0-5
extern const unsigned char g_comboEventMsg[];       // 0x003A4B04 (event + kind * 3; 0x40 = the takedown message)
extern const unsigned char g_slamMsgOwn[];          // 0x003A4B18 (slam kind * 4 + weak + bonus * 2)
extern const unsigned char g_slamMsgVictim[];       // 0x003A4B28 (the victim's message for the same slam)

// Post the message on a combo and, in a scoring mode, add the points to its racer's totals.
// esc246 (ddc): forceinline, racer by const reference, the stats block (+0x10D0) as a pointer.
static __forceinline void MvpComboAward(CScoreCombo *combo, CRacer *const &racer, int msg, int value)
{
    combo->Post(msg, value, 1, false);
    char *stats = (char *)racer + 0x10D0;
    if (RawAt<CB3GameMode *>(g_session, 0x1B8)->ScoreFlags() & 1) {
        int n = (int)(float)value;
        RawAt<int>(stats, 0x4C) += n;
        RawAt<int>(stats, 0xB0) += n;
    }
}

// FUNCTION: 0x0019a050
// One scoring event on a racer's combo (kind: 1 streak, 3/4 takedown kinds, 5 slam; victim the other racer).
// A repeat on the same victim within a second of the last step grows the combo count (kind 2, or 3 when the
// victim's own combo targets us and is newer; 4 for another victim) and posts the repeat message and points on
// both sides. Otherwise the event's message: slams from the slam tables (own and victim), others from the event
// table, where 0x40 is a takedown (0x41/0x43 with the trade bonus flag +0x11EE, else 0x40/0x42). Records the
// victim and the time on both.
// esc246 (ddc body): separate time stores in both chain arms, the repeat level and the table index computed
// at each read, the slam index built up in steps, 1.0f read as g_k3B168C[0].
void __stdcall ScoreComboStep(CScoreCombo *combo, int kind, CRacer *victim, int value, int event)
{
    char *c = (char *)combo;
    CRacer *racer = combo->m_racer;
    float now = RawAt<float>(racer, 0x10DC);
    bool reset = false;
    if (RawAt<CRacer *>(c, 0xD4) != victim && (kind == 3 || kind == 4))
        reset = true;
    unsigned msg, msg2;
    if (RawAt<int>(c, 0xE4) == 0 || reset) {
        RawAt<int>(c, 0xE4) = 1;
        RawAt<int>(c, 0xE8) = 0;
        RawAt<bool>(c, 0xEC) = kind == 5;
        RawAt<float>(c, 0xDC) = RawAt<float>(racer, 0x10DC);
    } else {
        if (kind != 5)
            RawAt<bool>(c, 0xEC) = reset;
        int k;
        if (RawAt<CRacer *>(c, 0xD4) == victim)
            k = (RawAt<CRacer *>(c, 0xF0) == victim && RawAt<float>(c, 0xF4) > RawAt<float>(c, 0xD8)) ? 3 : 2;
        else
            k = 4;
        if (RawAt<float>(racer, 0x10DC) > RawAt<float>(c, 0xDC) + g_k3B168C[0]) {
            if (RawAt<int>(c, 0xE4) == k) {
                RawAt<int>(c, 0xE8) += 1;
                RawAt<float>(c, 0xDC) = RawAt<float>(racer, 0x10DC);
            } else {
                RawAt<int>(c, 0xE4) = k;
                RawAt<int>(c, 0xE8) = 1;
                RawAt<float>(c, 0xDC) = RawAt<float>(racer, 0x10DC);
            }
            int level = Min(RawAt<int>(c, 0xE8), 2);
            int bonus;
            if (RawAt<bool>(c, 0xEC)) {
                msg = g_comboRepeatMsgSlam[COMBO_REPEAT(level, RawAt<int>(c, 0xE4))];
                bonus = g_comboRepeatPointsSlam[COMBO_REPEAT(level, RawAt<int>(c, 0xE4))];
            } else {
                msg = g_comboRepeatMsg[COMBO_REPEAT(level, RawAt<int>(c, 0xE4))];
                bonus = g_comboRepeatPoints[COMBO_REPEAT(level, RawAt<int>(c, 0xE4))];
            }
            if (msg)
                MvpComboAward(combo, combo->m_racer, msg, value + bonus);
            if (k == 3)
                MvpComboAward((CScoreCombo *)((char *)victim + 0x11F4), victim, msg, bonus + value);
            if (msg)
                goto done;
        }
    }
    bool victimPoints = false;
    if (kind == 5) {
        int i = 0;
        if (RawAt<char>(c, 4))
            i = 1;
        if (RawAt<char>(c, 5))
            i += 2;
        i += RawAt<int>(c, 0) * 4;
        msg2 = g_slamMsgVictim[i];
        msg = g_slamMsgOwn[i];
    } else {
        msg = g_comboEventMsg[event + kind * 3];
        if (msg == 0x40) {
            if (RawAt<char>(combo->m_racer, 0x11EE)) {
                msg = 0x41;
                msg2 = 0x43;
            } else {
                msg2 = 0x42;
            }
        } else {
            msg2 = msg;
            victimPoints = true;
        }
    }
    if (msg)
        MvpComboAward(combo, combo->m_racer, msg, value);
    if (msg2)
        MvpComboAward((CScoreCombo *)((char *)victim + 0x11F4), victim, msg2, victimPoints ? value : 0);
done:
    RawAt<int>(c, 0xE0) = kind;
    RawAt<float>(c, 0xD8) = now;
    RawAt<CRacer *>(c, 0xD4) = victim;
    RawAt<CRacer *>(victim, 0x12E4) = combo->m_racer;
    RawAt<float>(victim, 0x12E8) = RawAt<float>(combo->m_racer, 0x10DC);
}

extern float g_takedownContactMin;      // 0x003F740C (0.5): contact time with a rival that counts for a takedown
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
#define g_scoreNumPlayers731F90 IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90 local player cars
#define g_scorePlayerCars667E90 IN_OBJECT(g_world, 0x59490, char (*)[])  // 0x00667E90 CPlayerCar[2], stride 0x4AD0

// Credit a crash of the racer owning `progress` to every rival that had it in contact (the contact timer
// +0x528[i] over 0.5 s, or the takedown flag +0x5B8 and the rival targeting it), within 160 units (25600 = 160^2):
// the rival's "took down slot s" time +0x15A8[s] and flags +0x15C0/+0x15C6. The racer that last slammed it (+0x5EC
// within a second of +0x5F0) gets the same, and the crash record's other racer (+0xC) when it is a local human.
// The game reads player-car+0x4AC5 even when the slot is out of range (null + 0x4AC5).
// esc678: vec4.h's LengthSq as a TU-local __forceinline copy: the game expands both uses below; with the header
// `inline` the whole-program link called the out-of-line copy 0x38BC0 for one (the harness expanded both).
static __forceinline float TakeDownLengthSq(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    return lenSq;
}
// FUNCTION: 0x00197430
// progress=ESI, record on the stack, ret 4.
void __stdcall UpdateTakeDownStats(CRaceProgress *progress, CRaceResult *record)
{
    char *p = (char *)progress;
    RawAt<int>(p, 0x50C) = 0;
    RawAt<char>(p, 0x506) = 0;
    RawAt<char>(p, 0x507) = 0;
    int i = 0;
    if (g_scoreRacerCount73A19C > 0) {
      float *contact = &RawAt<float>(p, 0x528);
      do {
        char *r = ((char **)g_racerSlots73A1A8)[i];
        if (*contact > g_takedownContactMin
            || (RawAt<char>(p, 0x5B8) && RawAt<int>(r, 0x1684) == RawAt<signed char>(RawAt<char *>(p, 0xC8), 0x19BC))) {
            char *me = RawAt<char *>(p, 0xC8);
            if (25600.0f > TakeDownLengthSq(Vec4Sub(RawAt<CVec4>(r, 0x40), RawAt<CVec4>(me, 0x40)))) {
                char takedown = RawAt<char>(p, 0x5B8);
                if (RawAt<int>(r, 0x134C) != 3 && !RawAt<char>(RawAt<char *>(r, 0x1198), 0x18FA)) {
                    int s = RawAt<signed char>(me, 0x19BC);
                    RawAt<float>(r, 0x15A8 + 4 * s) = RawAt<float>(r, 0x10DC);
                    RawAt<char>(r, 0x15C0 + s) = 0;
                    RawAt<char>(r, 0x15C6 + s) = takedown;
                }
            }
        }
        i++;
        contact++;
      } while (i < g_scoreRacerCount73A19C);
    }
    if (RawAt<float>(p, 0x5F0) != -1.0f && !(RawAt<float>(p, 0xC) > RawAt<float>(p, 0x5F0) + g_scoreWindow)
        && RawAt<char *>(p, 0x5EC)) {
        char *o = RawAt<char *>(p, 0x5EC);
        char *me = RawAt<char *>(p, 0xC8);
        if (25600.0f > TakeDownLengthSq(Vec4Sub(RawAt<CVec4>(o, 0x40), RawAt<CVec4>(me, 0x40)))) {
            RawAt<char *>(o, 0x15D8) = me;
            if (RawAt<int>(o, 0x134C) != 3 && !RawAt<char>(RawAt<char *>(o, 0x1198), 0x18FA)) {
                int s = RawAt<signed char>(RawAt<char *>(p, 0xC8), 0x19BC);
                RawAt<float>(o, 0x15A8 + 4 * s) = RawAt<float>(o, 0x10DC);
                RawAt<char>(o, 0x15C0 + s) = 0;
                RawAt<char>(o, 0x15C6 + s) = 0;
            }
        }
    }
    if (record) {
        char *r = RawAt<char *>(record, 0xC);
        if (r && RawAt<char>(r, 0x18FA) && RawAt<int>(r, 0x1920) == 0) {
            int n = RawAt<int>(r, 0x27D0);
            char *pc = n < g_scoreNumPlayers731F90 ? g_scorePlayerCars667E90 + n * 0x4AD0 : 0;
            if (RawAt<char>(pc, 0x4AC5) && RawAt<int>(r, 0x134C) != 3) {
                int s = RawAt<signed char>(RawAt<char *>(p, 0xC8), 0x19BC);
                RawAt<float>(r, 0x15A8 + 4 * s) = RawAt<float>(r, 0x10DC);
                RawAt<char>(r, 0x15C0 + s) = 1;
                RawAt<char>(r, 0x15C6 + s) = 0;
            }
        }
    }
}

// ---- mvploop82: the takedown award (was a trap in the MVP link: no takedown points, no takedown kind counts, so the
// TAKEDOWN BREAKDOWN rows stayed 0 and BURNOUT POINTS' TAKEDOWN BONUS row too) ----
#include "camera/tracktables.h"         // FindTrackIndex 0x158640, GetTrackRegion 0x1586A0
#include "traffic/trafficcar.h"         // g_trafficDrivers 0x625FB0
#include "world/trafficnet.h"           // g_trafficWorld 0x6137E0
#include "world/worldstream.h"          // CWorldStream::SectionOfB 0x19CEE0

extern int   g_takedownPoints;          // 0x003F746C (1000) a takedown
extern int   g_revengePoints;           // 0x003F7470 (350) the revenge bonus
extern int   g_aftertouchPoints;        // 0x003F7474 (150) an aftertouch takedown (message 0xA9)
extern int   g_takedownSlamPoints;      // 0x003F7478 (250) the flagB takedown (message from g_slamMessages)
extern float g_takedownChainWindowA;    // 0x003F7410 (1.0) s between takedowns for the quick chain
extern float g_takedownChainWindowB;    // 0x003F7414 (30.0) s for the long chain
extern int   g_takedownChainPoints[8];  // 0x003F7508 quick chain [0..], long chain [3..] (the game indexes up to 4)
extern const unsigned char g_slamMessages[5];   // 0x003A4B38

// A signature-takedown zone: a track section range where a racer takedown gets its own message (67 entries).
struct STakedownZone
{
    CgsID         track;                // +0x00 the track id (compared with g_raceState.f0c/f10)
    unsigned char msg;                  // +0x08
    unsigned char sectionMin;           // +0x09
    unsigned char sectionMax;           // +0x0A
    unsigned char pad[5];
};
extern const STakedownZone g_takedownZones[67];  // 0x003A4BC0
// A signature takedown on a traffic model in a region (8 entries).
struct STakedownCar
{
    int region;                         // +0x00 GetTrackRegion
    int variant;                        // +0x04 the driver's +0x171, < 0 = any
    CgsID model;                        // +0x08 the traffic model's id
    int msg;                            // +0x10
    int pad;
};
extern const STakedownCar g_takedownCars[8];     // 0x003A4FF0

#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))     // esc449: RawAt is a call under inline_depth(0)

// CScoreCombo::Post for kind 3, expanded in place (the revenge award of Credit): keeps the highest message while it
// shows, and pays no points in a mode that does not count them.
static __forceinline void PostHere(CScoreCombo *combo, int msg, int points, bool force)
{
    if (g_game.IsShowingReplay())
        return;
    if (combo->m_award > msg) {
        if (g_game.current->mode->ScoreFlags() & 3)
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_11 = force;
        if (!RAWF(char, combo->m_racer, 0x18FA) || force) {    // RacerNoAwards
            if (!(g_game.current->mode->ScoreFlags() & 3))
                points = 0;
            combo->m_award = msg;
            combo->m_awardValue = Max(points, combo->m_awardValue);
            combo->m_awardTime = RAWF(float, combo->m_racer, 0x10DC);
            combo->m_showAward = true;
        }
    }
}

// FUNCTION: 0x001994d0 (h4e 116 -> MATCH: Min / Max called directly instead of through __forceinline wrappers: a wrapper's
// argument temp takes a scratch register turn, which had rotated EAX / ECX / EDX from the first call on (87 -> 10 -> 0);
// `m_08` read again for `driver` instead of a shared local (87: the game reads +0x173 twice).
// History: h3e 340 -> 116, about 60 forms: the revenge award through PostHere, whose
// parameters give the game's esi = points / edi = 0xA7 copies (315, and combo lands in EBP); `Min(n - 1, 4) - 1` in
// the long chain; one `signature` local for the bit; +0xAC through a named pointer; `driver` as its own copy and the
// two variant arms each setting the message (206 -> 170); the model id as one CgsID local (123) and both table ids
// compared as CgsIDs, which puts the loop pointers on sectionMin / variant like the game; `points` loaded after
// `msg` (the game's prologue row for row; 107 with it at the top, but then the prologue differs).
// Left: the switch and the `== 4` test share one byte load in ours (the game reads +0x173 twice) and the variant is
// compared in memory; a volatile read, or the variant in a local, moves `single` into EBX (303-313). From the slam
// arm on the scratch registers are one step rotated (game ECX, ours EAX): that is most of the remaining rows.
// Superseded notes: w59e 375 -> 340: the zone and car loops index the tables at every use (`g_takedownCars[i].msg` after the break; the game re-indexes `shl eax,4; movzx eax,[eax+0x3a4bc8]` / `lea edx,[edi+edi*2]; [edx*8+0x3a5000]` while the compares walk an induction pointer, so `i` stays live) instead of a `const STakedownCar &e` / `const STakedownZone &z` reference (375 -> 346), and `points` is declared right after `now` before `single` (340); left: the game's IV pointers sit on other fields (zones: sectionMin, ours trackB; cars: variant, ours idA), the game keeps `points` in EBX on the non-slam path (cached copy of its slot) and `single` / the zone loop's `i` in stack slots, ours gives EBX to `single` / `i`, the points load sits after the slam test in the game (ours at the top); w49c 436 -> 375: the harness stand-in CWorldStream::SectionOfB (harness/score/score.credit.cpp) takes this=ECX, slot=ESI like the game (the esc356 two-call body; conv line DIFF(regs) before; 0x198E60 stays 14); FindTrackIndex's stand-in now reads both CgsID dwords (conv probe said stack[+4] only, cosmetic); then: MVP draft from the disassembly, mvploop82; w23a (436, no change): the allocation differs function-wide, not one block: the game homes combo in EBP, `points` in EBX (loaded at +0x7F) and keeps `single` (the `sete` at +0x1F), `special` and `victim` in stack slots (victim reloaded into EDX per stretch), ours homes combo in ESI, `single` in EBX and `points` in a slot. Tried: `single` as a direct g_raceState.numLocal == 1 at both uses (478), CONV_EXPOSE(victim) (puts victim in its slot like the game, 435, `single` still takes EBX: dropped, adds an __asm for 1 point); esc550 479 -> 428: out of the function-wide inline_depth(0), Min/Max through the ScMin/ScMax wrappers (lifted without them: 479); left: the game takes combo from the stack into EBP (ours ESI), `single` kept in a stack byte, the 0x128 counter re-read after the Min call; esc449: RawAt/RacerNoAwards written as the RAWF macro (they were 34 out-of-line calls under the function's inline_depth(0); the game makes 16, the Min/Max/Post/table/vcall ones); esc646: score 436 since esc583 pinned this to its declared thiscall in score.drv.cpp (the game's convention; 0x198E60 22 -> 14): the 428 was measured under LTCG's custom convention, so 436 is the faithful number, kept)
// Credits `combo`'s racer with a takedown of `victim`: picks the message (standard 0x93, the traffic kind 0x94..0x9C,
// a racer 0x9D, a signature zone/car from the tables, aftertouch 0xA9, or the flagB kind), posts it with the
// points, counts the kind (racer +0x118C flagB, +0x1190 signature, +0x1194 standard: the TAKEDOWN BREAKDOWN rows),
// pays the quick/long chain and the revenge bonus, and adds the points to the racer's totals (+0x4C, +0xAC).
void CAwardTracker::Credit(CScoreCombo *combo, CRacer *victim, unsigned char flagA, unsigned char flagB)
{
    float now = RAWF(float, combo->m_racer, 0x10DC);
    bool single = g_raceState.numLocal == 1;
    if (this) {
        RAWF(bool, combo, 9) = m_byRacer;
        RAWF(char *, combo, 0xC) = m_08;
    } else {
        RAWF(bool, combo, 9) = false;
        RAWF(char *, combo, 0xC) = 0;
    }
    RAWF(char, combo, 7) = (char)flagA;
    RAWF(char, combo, 8) = (char)flagB;
    RAWF(char, combo, 6) = RAWF(char, combo->m_racer, 0x1689 + RAWF(signed char, victim, 0x19BC));
    RAWF(float, combo, 0xF8 + RAWF(signed char, victim, 0x19BC) * 4) = now;
    int msg = 0x93;
    int points = g_takedownPoints;
    if (RAWF(char, combo, 8)) {
        msg = g_slamMessages[Min(RAWF(int, combo, 0x128), 4)];
        RAWF(int, combo, 0x128)++;
        RAWF(int, combo->m_racer, 0x118C)++;
        points = g_takedownSlamPoints;
        combo->Post(msg, points, 3, true);
    } else {
        bool special = false;
        if (this) {
            if (m_byRacer) {
                msg = 0x9D;
                if (single && RAWF(char, victim, 0x15CC) == 1) {
                    for (int i = 0; i < 67; i++) {
                        if (*(const CgsID *)&g_raceState.f0c != g_takedownZones[i].track)
                            continue;
                        char *car = (char *)g_slotCars[RAWF(signed char, victim, 0x19BC)].car;
                        int slot = RAWF(signed char, car, 0x216);
                        if (slot < 0)
                            continue;
                        int section = g_worldStreams[RAWF(signed char, car, 0x217)].SectionOfB(slot);
                        if (section >= g_takedownZones[i].sectionMin && section <= g_takedownZones[i].sectionMax) {
                            msg = g_takedownZones[i].msg;
                            points = 1500;
                            special = true;
                            break;
                        }
                    }
                }
            } else if (m_byTraffic) {
                switch (RAWF(signed char, m_08, 0x173)) {
                case 1: msg = 0x94; break;
                case 2: msg = 0x95; break;
                case 3: msg = 0x96; break;
                case 4: msg = 0x97; break;
                case 5: msg = 0x98; break;
                case 7: msg = 0x99; break;
                case 8: msg = 0x9A; break;
                case 9: msg = 0x9B; break;
                case 11: msg = 0x9C; break;
                }
                if (single) {
                    char *driver = m_08;
                    if (RAWF(char, driver, 0x173) == 4) {
                        char *tow = RAWF(char *, RAWF(char *, RAWF(char *, driver, 0x16C), 0xC), 0x2424);
                        if (tow)
                            driver = (char *)&g_trafficDrivers[RAWF(unsigned char, tow, 0x2429)];
                    }
                    CgsID model = ((const CgsID *)((char *)&g_trafficSystem + 0x34390))[RAWF(unsigned char, driver, 0x176)];
                    int track = FindTrackIndex(*(CgsID *)&g_raceState.f0c);
                    if (track != -1) {
                        for (int i = 0; i < 8; i++) {
                            if (GetTrackRegion(track) != g_takedownCars[i].region || model != g_takedownCars[i].model)
                                continue;
                            if (g_takedownCars[i].variant >= 0) {
                                if (RAWF(char, driver, 0x171) == (char)g_takedownCars[i].variant) {
                                    msg = g_takedownCars[i].msg;
                                    points = 1500;
                                    special = true;
                                    break;
                                }
                            } else {
                                msg = g_takedownCars[i].msg;
                                points = 1500;
                                special = true;
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (RAWF(char, combo, 7) && !special) {
            msg = 0xA9;
            points = g_aftertouchPoints;
        }
        combo->Post(msg, points, 3, combo->m_11);
        RAWF(int, combo, 0x12C) = -1;
        if (special) {
            if (msg >= 0xAF && msg <= 0xC2) {
                int signature = msg - 0xAF;
                RAWF(int, combo, 0x12C) = signature;
                RAWF(unsigned, combo->m_racer, 0x1178) |= 1u << signature;
            }
            RAWF(int, combo->m_racer, 0x1190)++;
        } else {
            RAWF(int, combo->m_racer, 0x1194)++;
        }
        float &quick = RAWF(float, combo, 0x110);
        if (quick > now || quick == -1.0f) {
            int n = ++RAWF(int, combo, 0x114);
            quick = g_takedownChainWindowA + now;
            if (n > 1) {
                int k = Min(n - 2, 4);
                points += g_takedownChainPoints[k];
                combo->Post(k + 0xA3, points, 3, combo->m_11);
            }
        }
        float &chain = RAWF(float, combo, 0x118);
        if (chain > now || chain == -1.0f) {
            int n = ++RAWF(int, combo, 0x11C);
            chain = g_takedownChainWindowB + now;
            if (n > 1) {
                int k = Min(n - 1, 4) - 1;
                points += g_takedownChainPoints[4 + k];
                combo->Post(k + 0x9F, points, 3, combo->m_11);
            }
        }
        if (RAWF(char, combo, 6)) {
            points += g_revengePoints;
            PostHere(combo, 0xA7, points, combo->m_11);
        }
    }
    CRaceProgress *p = (CRaceProgress *)((char *)combo->m_racer + 0x10D0);
    if (g_game.current->mode->ScoreFlags() & 3) {
        int v = (int)(float)points;
        int *takedownTotal = &RAWF(int, p, 0xAC);
        RAWF(int, p, 0x4C) += v;
        *takedownTotal += v;
    }
}
#undef RAWF

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k38994C = 2.2369363f;               // 0x0038994C
extern const unsigned g_flashPatterns[16] = {            // 0x003A2638
    0x1d4e8e27, 0xf680bd1d, 0xa0e08104, 0xfe78fe7d, 0x8d275659, 0xaa48e76f, 0x968cd67, 0xa2a80144, 0xf079ceff,
    0xa6024301, 0xd3b84fbb, 0xa35973df, 0xace24141, 0x12094208, 0xff387e00, 0xa5434220,
};
extern const unsigned char g_comboRepeatMsg[6] = { 101, 102, 102, 102, 103, 104 }; // 0x003A4AF0
extern const unsigned char g_comboRepeatMsgSlam[6] = { 105, 107, 109, 110, 111, 112 }; // 0x003A4AFC
extern const unsigned char g_comboEventMsg[15] = { 55, 56, 57, 58, 59, 60, 61, 62, 63, 68, 68, 68, 64, 64, 64 }; // 0x003A4B04 (b6x: event + kind * 3, kind 0-4)
extern const unsigned char g_slamMsgOwn[16] = {          // 0x003A4B18
    69, 70, 71, 72, 85, 86, 87, 88, 93, 94, 95, 96, 77, 78, 79, 80,
};
extern const unsigned char g_slamMsgVictim[16] = {       // 0x003A4B28
    73, 74, 75, 76, 89, 90, 91, 92, 97, 98, 99, 100, 81, 82, 83, 84,
};
extern const unsigned char g_slamMessages[5] = { 170, 171, 172, 173, 174 }; // 0x003A4B38
extern const STakedownZone g_takedownZones[67] = {       // 0x003A4BC0
    { 0xC4BD58A3C4BD4000ui64, 177, 0, 4, { 0 } }, { 0xC4BD58A3C4BD4000ui64, 178, 5, 18, { 0 } },
    { 0xC4BD58A3C4BD4000ui64, 177, 19, 255, { 0 } }, { 0xC4BD58A3C4E45000ui64, 177, 0, 24, { 0 } },
    { 0xC4BD58A3C4E45000ui64, 178, 25, 34, { 0 } }, { 0xC4BD58A3C4E45000ui64, 177, 35, 255, { 0 } },
    { 0xC4BD58C9EA5D4000ui64, 175, 0, 255, { 0 } }, { 0xC4BD58C9EA845000ui64, 175, 0, 255, { 0 } },
    { 0xC4BD9418691D4000ui64, 175, 0, 255, { 0 } }, { 0xC4BD941869445000ui64, 175, 0, 255, { 0 } },
    { 0xC4BDA5FA0C1D4000ui64, 177, 0, 59, { 0 } }, { 0xC4BDA5FA0C1D4000ui64, 175, 60, 255, { 0 } },
    { 0xC4BDA5FA0C445000ui64, 175, 0, 59, { 0 } }, { 0xC4BDA5FA0C445000ui64, 177, 60, 255, { 0 } },
    { 0xC4BDA62031BD4000ui64, 177, 0, 82, { 0 } }, { 0xC4BDA62031BD4000ui64, 178, 83, 255, { 0 } },
    { 0xC4BDA62031E45000ui64, 178, 0, 13, { 0 } }, { 0xC4BDA62031E45000ui64, 177, 14, 255, { 0 } },
    { 0x67E5FE8044BD4000ui64, 184, 0, 59, { 0 } }, { 0x67E5FE8044BD4000ui64, 183, 60, 255, { 0 } },
    { 0x67E5FE8044E45000ui64, 183, 0, 24, { 0 } }, { 0x67E5FE8044E45000ui64, 184, 25, 255, { 0 } },
    { 0x67E5FEA66A5D4000ui64, 186, 0, 9, { 0 } }, { 0x67E5FEA66A5D4000ui64, 185, 10, 29, { 0 } },
    { 0x67E5FEA66A5D4000ui64, 186, 30, 255, { 0 } }, { 0x67E5FEA66A845000ui64, 185, 0, 19, { 0 } },
    { 0x67E5FEA66A845000ui64, 186, 20, 255, { 0 } }, { 0x67E5FECC8FFD4000ui64, 187, 0, 255, { 0 } },
    { 0x67E5FECC90245000ui64, 187, 0, 255, { 0 } }, { 0x67E639F4E91D4000ui64, 184, 0, 69, { 0 } },
    { 0x67E639F4E91D4000ui64, 183, 70, 255, { 0 } }, { 0x67E639F4E9445000ui64, 183, 0, 59, { 0 } },
    { 0x67E639F4E9445000ui64, 184, 60, 255, { 0 } }, { 0x67E63A1B0EBD4000ui64, 186, 0, 9, { 0 } },
    { 0x67E63A1B0EBD4000ui64, 185, 10, 49, { 0 } }, { 0x67E63A1B0EBD4000ui64, 187, 50, 89, { 0 } },
    { 0x67E63A1B0EBD4000ui64, 186, 90, 255, { 0 } }, { 0x67E63A1B0EE45000ui64, 186, 0, 9, { 0 } },
    { 0x67E63A1B0EE45000ui64, 187, 10, 89, { 0 } }, { 0x67E63A1B0EE45000ui64, 185, 90, 119, { 0 } },
    { 0x67E63A1B0EE45000ui64, 186, 120, 255, { 0 } }, { 0x67E64BD68C1D4000ui64, 186, 0, 14, { 0 } },
    { 0x67E64BD68C1D4000ui64, 185, 15, 29, { 0 } }, { 0x67E64BD68C1D4000ui64, 184, 30, 54, { 0 } },
    { 0x67E64BD68C1D4000ui64, 183, 55, 255, { 0 } }, { 0x67E64BD68C445000ui64, 183, 0, 69, { 0 } },
    { 0x67E64BD68C445000ui64, 184, 70, 89, { 0 } }, { 0x67E64BD68C445000ui64, 185, 90, 109, { 0 } },
    { 0x67E64BD68C445000ui64, 186, 110, 255, { 0 } }, { 0x67E64BFCB1BD4000ui64, 187, 0, 255, { 0 } },
    { 0x67E64BFCB1E45000ui64, 187, 0, 255, { 0 } }, { 0x505305F59F1D4000ui64, 189, 0, 255, { 0 } },
    { 0x505305F59F445000ui64, 189, 0, 255, { 0 } }, { 0x5053061BC4BD4000ui64, 191, 0, 7, { 0 } },
    { 0x5053061BC4BD4000ui64, 192, 8, 255, { 0 } }, { 0x5053061BC4E45000ui64, 192, 0, 34, { 0 } },
    { 0x5053061BC4E45000ui64, 191, 35, 255, { 0 } }, { 0x50530641EA5D4000ui64, 193, 0, 29, { 0 } },
    { 0x50530641EA5D4000ui64, 194, 30, 35, { 0 } }, { 0x50530641EA5D4000ui64, 193, 36, 255, { 0 } },
    { 0x50530641EA845000ui64, 193, 0, 14, { 0 } }, { 0x50530641EA845000ui64, 194, 15, 19, { 0 } },
    { 0x50530641EA845000ui64, 193, 21, 255, { 0 } }, { 0x50534190691D4000ui64, 193, 0, 129, { 0 } },
    { 0x50534190691D4000ui64, 189, 130, 255, { 0 } }, { 0x5053419069445000ui64, 189, 0, 39, { 0 } },
    { 0x5053419069445000ui64, 193, 40, 255, { 0 } },
};
extern const STakedownCar g_takedownCars[8] = {          // 0x003A4FF0
    { 0, -1, 0xBEE0FDB3A1396000ui64, 179, 0 }, { 0, 2, 0x77042838671C1400ui64, 180, 0 },
    { 0, -1, 0x7704283867403600ui64, 176, 0 }, { 1, -1, 0xBEE0FDB3A1396000ui64, 181, 0 },
    { 1, -1, 0x77042838673E4200ui64, 182, 0 }, { 1, -1, 0x7704283867413000ui64, 188, 0 },
    { 2, -1, 0x5B55839B95F5FE00ui64, 190, 0 }, { 2, -1, 0x7704283867163800ui64, 194, 0 },
};
float g_score3F73A0 = 5.0f;                              // 0x003F73A0
float g_score3F73A4 = 2.0f;                              // 0x003F73A4
float g_oncomingMinSpeed = 30.0f;                        // 0x003F73A8
float g_oncomingMinTime = 10.0f;                         // 0x003F73AC
float g_oncomingBoostRate = 0.3f;                        // 0x003F73B0
float g_driftMinSpeed = 30.0f;                           // 0x003F73B4
float g_driftMinTime = 10.0f;                            // 0x003F73B8
float g_driftBoostRate = 1.0f;                           // 0x003F73BC
float g_nearTrafficMargin = 2.0f;                        // 0x003F73C0
float g_score3F73C4 = 30.0f;                             // 0x003F73C4
float g_score3F73C8 = 30.0f;                             // 0x003F73C8
float g_score3F73CC = 60.0f;                             // 0x003F73CC
float g_boostMsgRange = 5.0f;                            // 0x003F73D0
float g_score3F73D4 = 8.0f;                              // 0x003F73D4
float g_score3F73D8 = 1.0f;                              // 0x003F73D8
float g_score3F73DC = 3.0f;                              // 0x003F73DC
float g_score3F73E0 = 70.0f;                             // 0x003F73E0
float g_score3F73E4 = 120.0f;                            // 0x003F73E4
float g_score3F73E8 = 0.5f;                              // 0x003F73E8
float g_slamBoostSeconds = 360.0f;                       // 0x003F73EC
float g_score3F73F0 = 0.3f;                              // 0x003F73F0
float g_score3F73F4 = 15.0f;                             // 0x003F73F4
float g_shuntBoost = 50.0f;                              // 0x003F73F8
float g_boostEarnBase = 720.0f;                          // 0x003F73FC
float g_takedownWindow = 1.0f;                           // 0x003F7400
float g_scoreWindow = 1.0f;                              // 0x003F7404
float g_score3F7408 = 0.5f;                              // 0x003F7408
float g_takedownContactMin = 0.5f;                       // 0x003F740C
float g_takedownChainWindowA = 1.0f;                     // 0x003F7410
float g_takedownChainWindowB = 30.0f;                    // 0x003F7414
float g_score3F7418 = 60.0f;                             // 0x003F7418
float g_score3F741C = 2.0f;                              // 0x003F741C
float g_takedownBoost = 3.0f;                            // 0x003F7420
float g_lapAwardBoostA = 120.0f;                         // 0x003F7424
float g_lapAwardBoostB = 240.0f;                         // 0x003F7428
float g_tradeBoost = 3.0f;                               // 0x003F742C
int g_takedownPointMul = 10;                             // 0x003F7430
int g_score3F7434 = 5;                                   // 0x003F7434
int g_tradePoints = 25;                                  // 0x003F7438
int g_shuntPoints = 50;                                  // 0x003F743C
int g_score3F7440 = 100;                                 // 0x003F7440
int g_tradePointsBonus = 15;                             // 0x003F7444
int g_slamPoints[4] = { 20, 20, 20, 20 };                // 0x003F7448
int g_slamPointsWeak[4] = { 30, 30, 30, 30 };            // 0x003F7458
int g_lapAwardPointsA = 500;                             // 0x003F7468
int g_takedownPoints = 1000;                             // 0x003F746C
int g_revengePoints = 350;                               // 0x003F7470
int g_aftertouchPoints = 150;                            // 0x003F7474
int g_takedownSlamPoints = 250;                          // 0x003F7478
int g_lapAwardPointsB = 1000;                            // 0x003F747C
int g_score3F7480 = 20;                                  // 0x003F7480
int g_lapLeadPoints = 250;                               // 0x003F7484
int g_awardValueC = 15;                                  // 0x003F7488
int g_awardValueB = 10;                                  // 0x003F748C
int g_score3F7490[4] = { 100, 250, 500, 1000 };          // 0x003F7490
int g_oncomingAwards[4] = { 100, 250, 500, 1000 };       // 0x003F74A0
int g_driftAwards[4] = { 100, 250, 500, 1000 };          // 0x003F74B0
int g_tailgatePoints[3] = { 5, 10, 15 };                 // 0x003F74C0
int g_score3F74CC[3] = { 5, 10, 15 };                    // 0x003F74CC
int g_comboValues[3] = { 5, 10, 15 };                    // 0x003F74D8
int g_score3F74E4[4] = { 5, 10, 15, 25 };                // 0x003F74E4
int g_positionPoints[5] = { 500, 400, 300, 200, 100 };   // 0x003F74F4 (b6x: entry 0 is position 1)
int g_comboRepeatPoints[6] = { 20, 30, 20, 30, 20, 50 }; // 0x003F75EC
int g_comboRepeatPointsSlam[6] = { 40, 50, 30, 40, 50, 75 }; // 0x003F7614
int g_3F7530[8] = { 100, 250, 500, 1000, 1250, 1500, 1750, 2000 }; // 0x003F7530
float g_score3F75B4 = 15.0f;                             // 0x003F75B4
float g_score3F75B8 = 7.0f;                              // 0x003F75B8
float g_score3F75BC = 15.0f;                             // 0x003F75BC
float g_score3F75C0 = 15.0f;                             // 0x003F75C0
float g_score3F75C4 = 0.5f;                              // 0x003F75C4
float g_score3F75C8 = 3.0f;                              // 0x003F75C8
float g_comboBoostRate = 15.0f;                          // 0x003F75CC
float g_score3F75D0 = 4.0f;                              // 0x003F75D0
float g_parallelAngle = 25.0f;                           // 0x0041A798
int g_score4A1E2C;                                       // 0x004A1E2C
// ==== end of data ====
