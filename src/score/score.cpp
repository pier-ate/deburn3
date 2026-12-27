// The score of a racer: boost and Burnout Points for air, oncoming, drift, near misses, slams, takedowns and the rest, the
// messages for them, lap and position bookkeeping, and the tuning values for all of it.
// The CRaceProgress sub-object (racer+0x10D0) keeps a back pointer to its CRacer at +0xC8.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"

const float krLapTimeUnset = 3.402823466e+38f;

#include "core/consts/fifty.h"

const float krScoreThree = 3.0f;

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krScoreValue04 = 0.4f;

#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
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
#include "gamemodes/memorytable.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krScoreZero             = 0.0f;
extern const char kScoreCfg[64] = "../Export/ValueDB/Score.cfg";    // 0x003A4990
const float krScoreOneA             = 1.0f;
const float krScoreOneB             = 1.0f;
const float krScoreOneC             = 1.0f;
const float krScoreSecondsPerMinute = 60.0f;
const float krScoreSlowestSpeed     = 40.0f;                            // mph
extern const int g_seriesPointTab[6] = { 6, 4, 3, 2, 1, 0 };   // 0x003A49E4
const float krScoreValue160         = 160.0f;
extern const int kScoreAirPoints[3] = { 20, 50, 150 };   // 0x003A4A00
#pragma comment(linker, "/alternatename:?g_scoreAirPoints3A4A00@@3PAHA=?kScoreAirPoints@@3QBHB")
extern const float kScoreEventLevels[4] = { 8.0f, 15.0f, 30.0f, 120.0f };   // 0x003A4A0C
#pragma comment(linker, "/alternatename:?g_scoreEvtVt3A4A0C_@@3PAMA=?kScoreEventLevels@@3QBMB")

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants495(float r) { return r * krScoreThree + r * krScoreValue04 + r * krScoreZero + r * krScoreOneA + r * krScoreOneB + r * krScoreOneC + r * krScoreSecondsPerMinute + r * krScoreSlowestSpeed + r * krScoreValue160; }

// ONLY-MATCHING: tells the compiler that other code may change g_slotCars. The linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeSlotCars[] = { g_slotCars };
#include "core/conv.h"
#include "core/valuedb.h"
#include "score/combo.h"
#include "ai/aibehaviour.h"

extern CScoreCombo *ScoreComboReset(CScoreCombo *combo);   // 0x1991F0 (returns `combo`)
extern int g_tailgatePoints[];                              // 0x3F74C0

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

static inline void *RacerOf(CRaceProgress *p) { return RawAt<void *>(p, 0xC8); }

// The next six and NetFlagSet_A / _B below set one bit for a slot in every connected player's record, in the byte tables at
// +0x4D8D (_A) and +0x4D93 (_B).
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


static __forceinline void RegisterScoreFloat(void *var, const char *name, const char *group,
                                             float min, float max, unsigned char count, int flags)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, kScoreCfg, flags);
    e->type = VALUE_FLOAT;
    e->var = var;
    e->count = count;
    e->min = min;
    e->max = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(kScoreCfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

static __forceinline void RegisterScoreInt(void *var, const char *name, const char *group, unsigned char count)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, kScoreCfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = count;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(kScoreCfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

extern float g_airMinDistance, g_airBoostRate, g_oncomingMinSpeed, g_oncomingMinDistance, g_oncomingBoostRate;
extern float g_driftMinSpeed, g_driftMinDistance, g_driftBoostRate, g_nearTrafficMargin;
extern float g_nearMissMinSpeed, g_nearMissChainMinSpeed, g_nearMissBoost, g_nearMissChainTime, g_crashEscapeRadius, g_crashEscapeInterval;
extern float g_crashEscapeClearTime, g_crashEscapeMinSpeed, g_crashEscapeBoost, g_slamBoost, g_rubbingBoost, g_rubbingMinTime;
extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost, g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam;
extern float g_takedownContactMin, g_takedownChainWindowA, g_takedownChainWindowB, g_doubleRevengeWindow, g_propHitChainTime;
extern float g_propHitBoost, g_lapAwardBoostA, g_lapAwardBoostB, g_crashBoostLossRatio;
extern int   g_propHitPoints, g_rubbingPoints, g_tradePoints, g_boostStartPoints, g_crashEscapePoints, g_tradePointsBonus;
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
extern int   g_score4A1E2C, g_youWereLuckyPoints, g_takedownDeniedPoints, g_lapAwardPointsB, g_nearMissPoints, g_lapLeadPoints;
extern int   g_slamPoints[4], g_superSlamPoints[4], g_airAwards[], g_oncomingAwards[], g_driftAwards[];
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[], g_takedownChainPoints[10];
extern int   g_roadRageTakedownPoints[];
extern float g_airMinima[], g_oncomingMinima[], g_driftMinima[], g_tailgateMinima[];
extern float g_rubbingMinima[], g_grindMinima[], g_nearMissMinima[];
extern float g_tailgateMaxDistance, g_psycheOutMinDistance, g_tailgateConeAngle, g_tailgateBoostRate, g_tailgateMinTime, g_grindMinTime;
extern float g_grindBoostRate, g_distanceMedals;

// FUNCTION: 0x00190430
// Registers the score tuning values (0x3F73A0..0x3F75D0) with the ValueDB while the game loads (CB3Game::LoadStep). The
// strings tell what each value is; some of our names say something else (g_propHitBoost is the boost for hitting a prop).
void RegisterScoreTuning()
{
    RegisterScoreFloat(&g_airMinDistance, "Minimum Air Distance (Metres)", "Score/Boost/Air", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_airBoostRate, "Boost value per Air metre (Boost units)", "Score/Boost/Air", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingMinSpeed, "Minimum Oncoming Speed (MPH)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingMinDistance, "Minimum Oncoming Distance (Metres)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_oncomingBoostRate, "Boost value per Oncoming metre (Boost units)", "Score/Boost/Oncoming", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftMinSpeed, "Minimum Drift Speed (MPH)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftMinDistance, "Minimum Drift Distance (Metres)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_driftBoostRate, "Boost value per Drift metre (Boost units)", "Score/Boost/Drift", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearTrafficMargin, "Near Miss Distance (Metres)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearMissMinSpeed, "Minimum Near Miss Speed (MPH)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearMissChainMinSpeed, "Minimum Near Miss Chain Speed (MPH)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearMissBoost, "Boost value per Near Miss (Boost units)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_nearMissChainTime, "Near Miss Chain Time (Seconds)", "Score/Boost/Near Miss", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashEscapeRadius, "Crash Escape Radius", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashEscapeInterval, "Time Between Crashing Near Misses (Seconds)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashEscapeClearTime, "Minimum Time Clear After Crash Escape", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashEscapeMinSpeed, "Minimum Crash Escape Speed (MPH)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashEscapeBoost, "Boost value per Crash Escape (Boost units)", "Score/Boost/Crash Escape", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_slamBoost, "Boost value lost or gained per Slam (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_rubbingBoost, "Boost value for rubbing (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_rubbingMinTime, "Min Contact Time For Rubbing (Seconds)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_tradeBoost, "Trading Paint Boost value (Boost units)", "Score/Boost/Aggressive", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_boostStartBoost, "Boost Start Boost value (Boost units)", "Score/Boost/Boost Start", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownBoost, "Takedown Boost value (Boost units)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_maxCrashWaitTime, "Maximum Crash Wait Time (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_maxCrashWaitTimeNoSlam, "Maximum Crash Wait Time - No Slam (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownContactMin, "Minimum Collide Time to enable Takedown - No Slam (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_carClearWaitTime, "Race Car Clear Wait Time (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownChainWindowA, "Time window for getting a double takedown(Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownChainWindowB, "Time window for getting a takedown spree (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_doubleRevengeWindow, "Time window for getting a double revenge takedown (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_propHitChainTime, "Prop Hit Chain time (Seconds)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_propHitBoost, "Prop Hit Boost value (Boost units)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_lapAwardBoostA, "Perfect Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_lapAwardBoostB, "Burnout Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashBoostLossRatio, "Ratio of Boost Lost After Crash", "Score/Boost/Crashing", 0.0f, 1.0f, 0, 2);

    RegisterScoreInt(&g_propHitPoints, "Prop Hit BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_rubbingPoints, "Rubbing BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_tradePoints, "Tradin' Paint BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_boostStartPoints, "Boost Start BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_crashEscapePoints, "Crash Escape BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_tradePointsBonus, "Burning Slam Extra BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapAwardPointsA, "Perfect Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownPoints, "Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_revengePoints, "Revenge Takedown Bonus BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_psycheOutPoints, "Psyche Out BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_aftertouchTakedownPoints, "Aftertouch Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_score4A1E2C, "No Mercy BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_youWereLuckyPoints, "Denied (You Were Lucky) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownDeniedPoints, "Denied (Takedown Denied) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapAwardPointsB, "Burnout Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_nearMissPoints, "Near Miss BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_lapLeadPoints, "Leading Race At End Of Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(g_airAwards, "Air Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_slamPoints, "Slam Type BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_superSlamPoints, "Super Slam Type BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_oncomingAwards, "Oncoming Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_driftAwards, "Drift Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_tailgatePoints, "Tailgate Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_rubbingAwards, "Rubbing Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_grindPoints, "Grinding Category BP", "Score/Burnout Points", 3);
    RegisterScoreInt(g_nearMissAwards, "Near Miss Category BP", "Score/Burnout Points", 4);
    RegisterScoreInt(g_positionPoints,"Take Race Position BP", "Score/Burnout Points", 5);
    RegisterScoreInt(g_takedownChainPoints, "Double Takedown BP", "Score/Burnout Points", 4);
    RegisterScoreInt((char *)g_takedownChainPoints + 0x10, "Takedown Spree BP", "Score/Burnout Points", 4);
    RegisterScoreInt((char *)g_takedownChainPoints + 0x20, "Double Revenge BP", "Score/Burnout Points", 2);
    RegisterScoreInt(g_roadRageTakedownPoints, "Road Rage Takedown BP", "Score/Burnout Points", 8);

    RegisterScoreFloat(g_airMinima, "Air Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_oncomingMinima, "Oncoming Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_driftMinima, "Drift Category Minima (Metres)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(g_tailgateMinima, "Tailgate Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_rubbingMinima, "Rubbing Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_grindMinima, "Grinding Category Minima (Seconds)", "Score/BP Categories", 0.0f, 0.0f, 3, 0);
    RegisterScoreFloat(g_nearMissMinima, "Near Miss Category Minima (Counts)", "Score/BP Categories", 0.0f, 0.0f, 4, 0);
    RegisterScoreFloat(&g_tailgateMaxDistance, "Max distance behind for tailgating (Metres)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_psycheOutMinDistance, "Min distance behind for psyche-out when tailgating (Metres)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_tailgateConeAngle, "Cone angle behind for tailgating (Degrees)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_tailgateBoostRate, "Extra boost per second", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_tailgateMinTime, "Minimum tailgating time to count as tailgating (Seconds)", "Score/Tailgating", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_grindMinTime, "Minimum time to grind before scoring (Seconds)", "Score/Grinding", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_grindBoostRate, "Extra boost per second", "Score/Grinding", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_distanceMedals, "Distance Travelled Medals (Miles)", "Score/Distance Travelled", 0.0f, 0.0f, 3, 0);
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
// The distance since the start line, 0 before it. The same as the header's inline CRaceProgress::LapProgress.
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
    packetsWritten = hdr.f08;
    if (data == 0) {
        unsigned p = g_memoryManager.m_snapshotBuffer.TryAcquire(g_memoryManager.mode);
        data = (void *)p;
        int limit = g_memoryManager.m_snapshotBuffer.size;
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

extern float g_airMinDistance, g_airBoostRate;                  // 0x3F73A0, 0x3F73A4
extern float g_oncomingMinSpeed, g_oncomingMinDistance, g_oncomingBoostRate;    // 0x3F73A8, 0x3F73AC, 0x3F73B0
extern float g_driftMinSpeed, g_driftMinDistance, g_driftBoostRate;             // 0x3F73B4, 0x3F73B8, 0x3F73BC
extern float g_nearTrafficMargin;                           // 0x3F73C0
extern float g_nearMissMinSpeed, g_nearMissChainMinSpeed, g_nearMissBoost;   // 0x3F73C4, 0x3F73C8, 0x3F73CC
extern float g_nearMissChainTime;                               // 0x3F73D0
extern float g_crashEscapeRadius, g_crashEscapeInterval, g_crashEscapeClearTime;   // 0x3F73D4, 0x3F73D8, 0x3F73DC
extern float g_crashEscapeMinSpeed, g_crashEscapeBoost;                  // 0x3F73E0, 0x3F73E4
extern float g_slamBoost;                            // 0x3F73EC
extern float g_rubbingBoost, g_rubbingMinTime;                  // 0x3F73F4, 0x3F73F0
extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost;   // 0x3F742C, 0x3F73F8, 0x3F73FC
extern float g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam, g_takedownContactMin;  // 0x3F7400, 0x3F7404, 0x3F7408, 0x3F740C
extern float g_takedownChainWindowA, g_takedownChainWindowB;    // 0x3F7410, 0x3F7414
extern float g_doubleRevengeWindow, g_propHitChainTime;                  // 0x3F7418, 0x3F741C (60.0, 2.0)
extern float g_propHitBoost, g_lapAwardBoostA, g_lapAwardBoostB;   // 0x3F7420, 0x3F7424, 0x3F7428
extern float g_crashBoostLossRatio;                                 // 0x3F73E8 (0.5)
extern int   g_propHitPoints, g_rubbingPoints;             // 0x3F7430, 0x3F7434
extern int   g_tradePoints, g_boostStartPoints, g_crashEscapePoints, g_tradePointsBonus;   // 0x3F7438, 0x3F743C, 0x3F7440, 0x3F7444
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
                                                            // 0x3F7468, 0x3F746C, 0x3F7470, 0x3F7474, 0x3F7478
extern int   g_score4A1E2C;                                 // 0x4A1E2C
extern int   g_youWereLuckyPoints, g_takedownDeniedPoints, g_lapAwardPointsB, g_nearMissPoints, g_lapLeadPoints;
                                                            // 0x3F7488, 0x3F748C, 0x3F747C, 0x3F7480, 0x3F7484
extern int   g_slamPoints[4], g_superSlamPoints[4];          // 0x3F7448, 0x3F7458
extern int   g_airAwards[], g_oncomingAwards[], g_driftAwards[];  // 0x3F7490, 0x3F74A0, 0x3F74B0
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[];  // 0x3F74CC, 0x3F74D8, 0x3F74E4, 0x3F74F4
extern int   g_takedownChainPoints[10];                      // 0x3F7508
extern int   g_roadRageTakedownPoints[];                                    // 0x3F7530
extern float g_airMinima[], g_oncomingMinima[], g_driftMinima[], g_tailgateMinima[];
extern float g_rubbingMinima[], g_grindMinima[], g_nearMissMinima[];
extern float g_tailgateMaxDistance, g_psycheOutMinDistance, g_tailgateConeAngle, g_tailgateBoostRate, g_tailgateMinTime, g_grindMinTime;
                                                            // 0x3F75B4 .. 0x3F75C8
extern float g_grindBoostRate, g_distanceMedals;               // 0x3F75CC, 0x3F75D0

// FUNCTION: 0x00192320
// Takes the score tuning values out of the ValueDB again at shutdown.
void UnregisterScoreTuning()
{
    UnregisterValue(&g_airMinDistance);
    UnregisterValue(&g_airBoostRate);
    UnregisterValue(&g_oncomingMinSpeed);
    UnregisterValue(&g_oncomingMinDistance);
    UnregisterValue(&g_oncomingBoostRate);
    UnregisterValue(&g_driftMinSpeed);
    UnregisterValue(&g_driftMinDistance);
    UnregisterValue(&g_driftBoostRate);
    UnregisterValue(&g_nearTrafficMargin);
    UnregisterValue(&g_nearMissMinSpeed);
    UnregisterValue(&g_nearMissChainMinSpeed);
    UnregisterValue(&g_nearMissBoost);
    UnregisterValue(&g_nearMissChainTime);
    UnregisterValue(&g_crashEscapeRadius);
    UnregisterValue(&g_crashEscapeInterval);
    UnregisterValue(&g_crashEscapeClearTime);
    UnregisterValue(&g_crashEscapeMinSpeed);
    UnregisterValue(&g_crashEscapeBoost);
    UnregisterValue(&g_slamBoost);
    UnregisterValue(&g_rubbingBoost);
    UnregisterValue(&g_rubbingMinTime);
    UnregisterValue(&g_tradeBoost);
    UnregisterValue(&g_boostStartBoost);
    UnregisterValue(&g_takedownBoost);
    UnregisterValue(&g_carClearWaitTime);
    UnregisterValue(&g_maxCrashWaitTime);
    UnregisterValue(&g_maxCrashWaitTimeNoSlam);
    UnregisterValue(&g_takedownContactMin);
    UnregisterValue(&g_takedownChainWindowA);
    UnregisterValue(&g_takedownChainWindowB);
    UnregisterValue(&g_doubleRevengeWindow);
    UnregisterValue(&g_propHitChainTime);
    UnregisterValue(&g_propHitBoost);
    UnregisterValue(&g_lapAwardBoostA);
    UnregisterValue(&g_lapAwardBoostB);
    UnregisterValue(&g_crashBoostLossRatio);
    UnregisterValue(&g_propHitPoints);
    UnregisterValue(&g_rubbingPoints);
    UnregisterValue(&g_tradePoints);
    UnregisterValue(&g_boostStartPoints);
    UnregisterValue(&g_crashEscapePoints);
    UnregisterValue(&g_tradePointsBonus);
    UnregisterValue(&g_lapAwardPointsA);
    UnregisterValue(&g_takedownPoints);
    UnregisterValue(&g_revengePoints);
    UnregisterValue(&g_psycheOutPoints);
    UnregisterValue(&g_aftertouchTakedownPoints);
    UnregisterValue(&g_score4A1E2C);
    UnregisterValue(&g_youWereLuckyPoints);
    UnregisterValue(&g_takedownDeniedPoints);
    UnregisterValue(&g_lapAwardPointsB);
    UnregisterValue(&g_nearMissPoints);
    UnregisterValue(&g_lapLeadPoints);
    UnregisterValue(g_slamPoints);
    UnregisterValue(g_superSlamPoints);
    UnregisterValue(g_airAwards);
    UnregisterValue(g_oncomingAwards);
    UnregisterValue(g_driftAwards);
    UnregisterValue(g_tailgatePoints);
    UnregisterValue(g_rubbingAwards);
    UnregisterValue(g_grindPoints);
    UnregisterValue(g_nearMissAwards);
    UnregisterValue(g_positionPoints);
    UnregisterValue(g_takedownChainPoints);
    UnregisterValue((char *)g_takedownChainPoints + 0x10);
    UnregisterValue((char *)g_takedownChainPoints + 0x20);
    UnregisterValue(g_roadRageTakedownPoints);
    UnregisterValue(g_airMinima);
    UnregisterValue(g_oncomingMinima);
    UnregisterValue(g_driftMinima);
    UnregisterValue(g_tailgateMinima);
    UnregisterValue(g_rubbingMinima);
    UnregisterValue(g_grindMinima);
    UnregisterValue(g_nearMissMinima);
    UnregisterValue(&g_tailgateMaxDistance);
    UnregisterValue(&g_psycheOutMinDistance);
    UnregisterValue(&g_tailgateConeAngle);
    UnregisterValue(&g_tailgateBoostRate);
    UnregisterValue(&g_tailgateMinTime);
    UnregisterValue(&g_grindMinTime);
    UnregisterValue(&g_grindBoostRate);
    UnregisterValue(&g_distanceMedals);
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
// A slam that another console reports (net callers at 0x102A86..): the two racers' cars go to SlamImpl.
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, CRaceProgress *other, int value)
{
    CONV_STACK(value);
    SlamImpl(g_slotCars[RawAt<CRacer *>(other, 0xC8)->progress.slot].car, g_slotCars[racer->progress.slot].car,
             value, flag);
}

// FUNCTION: 0x001976d0 RegisterNetworkTradingPaint
// The same for trading paint.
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

void __stdcall UpdateTakeDownStats(CRaceProgress *progress, CRaceResult *record);   // 0x197430 (below)
void FxBeginResult(const CRaceResult *result, void *effect);                        // 0x17ABB0 (crashrecorder.cpp)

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
// The minutes are computed twice: t / 60.0f and t * (1.0f / 60.0f) must both stay as written.
float TruncateTimeToHundredths(float t)
{
    if (t == krLapTimeUnset || t == 0.0f)
        return t;
    float rest = t - (float)(int)(t / 60.0f) * 60.0f;     // must be a literal, not a named constant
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
void ScoreTailgateAward(CScoreCombo *combo, void *tracker);

extern float g_maxCrashWaitTime;             // 0x003F7404 (1.0)
extern float g_propHitBoost;           // 0x003F7420 (3.0)
extern int   g_propHitPoints;        // 0x003F7430 (10)
extern int   g_youWereLuckyPoints;             // 0x003F7488 (15)
extern int   g_takedownDeniedPoints;             // 0x003F748C (10)
void __fastcall Func_197920(CRaceProgress *progress, int arg);
// FUNCTION: 0x001942f0
// True if this racer is ahead of racer y. Splits are compared with wrap-around over half the split count on a circuit; at
// the same place the higher slot number wins. The long if / else forms must stay (order of the code).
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
// The racer hit a prop: bumps the counters (+0x588 all, +0x590 the current chain, +0x594 the longest), adds boost and, when
// the mode scores, points times the chain. g_propHitBoost and g_propHitPoints are the prop values. The time must be
// copied as an int, and the chain computed into a local before the stores.
void HandlePropHit(CRaceProgress *p)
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
        p->boostBar.Add(g_propHitBoost);
        int n = RawAt<int>(p, 0x590) * g_propHitPoints;
        if (g_game.current->mode->GetScoreModeFlags() & 1) {
            int pts = (int)(float)n;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB8) += pts;
        }
    }
}
void ScoreComboPostB(CScoreCombo *combo);
void ScoreComboPostC(CScoreCombo *combo);

// FUNCTION: 0x00197920 ?Func_197920@@YIXPAUCRaceProgress@@H@Z
// Remembers `arg`'s attacker id in the per-racer slot table (8 entries at +0x3E8, time at +0x3F0).
// The window test must stay `!(time > field + g)` with the field read twice.
void __fastcall Func_197920(CRaceProgress *p, int arg)
{
    if (p->state == 3)
        return;
    if (RacerNoAwards((CRacer *)RacerOf(p)))
        return;
    if (RawAt<float>(p, 0x5F0) != -1.0f) {
        if (!(p->time > RawAt<float>(p, 0x5F0) + g_maxCrashWaitTime) && RawAt<int>(p, 0x5EC) != 0) {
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
// if any, has been crossed).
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

#include "vehicle/raceresults.h"
#include <float.h>

// The session's scoring interface at g_session+0x1B8 (only slot 16 is used here).
class ISessionScoring
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual int CountsScore();
    virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset(); virtual void OnPostCrashReset();
    virtual void OnNonFatalCollision(); virtual void OnPropHit();
    virtual void Hit(CRacer *victim, CRacer *attacker);     // slot 23 (0x5C)
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType(); virtual void IsTurnBased(); virtual void IsCooperative();
    virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring();
    virtual float ScoreScale();                             // slot 43 (0xAC)
};
static inline ISessionScoring *SessionScoring() { return RawAt<ISessionScoring *>(g_session, 0x1B8); }

extern int g_positionPoints[];                  // 0x003F74F4
void ProgressReplayHook(CRaceProgress *p);      // 0x198390
#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C

// FUNCTION: 0x00197180
// Awards the points for each position gained since the last update (only with more than one human player).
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

// FUNCTION: 0x00197840 HandleCrashReset
// Clears the per-lap score state.
void HandleCrashReset(CRaceProgress *p)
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
// Pays out the two "Denied" awards ("You Were Lucky" g_youWereLuckyPoints, "Takedown Denied" g_takedownDeniedPoints) while the crash wait
// time (g_maxCrashWaitTime) since the other racer's hit is still running.
void ScoreWindowAwards(CRaceProgress *p)
{
    if (!RawAt<bool>(p, 0x5E5))
        return;
    if (RawAt<float>(p, 0x5F0) == -1.0f)
        return;
    float lim = g_maxCrashWaitTime + RawAt<float>(p, 0x5F0);
    if (p->time > lim)
        return;
    char *victim = RawAt<char *>(p, 0x5EC);
    if (!victim)
        return;
    if (RawAt<bool>(p, 0x5E6)) {
        ScoreComboPostC((CScoreCombo *)((char *)p + 0x124));
        int value = g_youWereLuckyPoints;
        if (SessionScoring()->CountsScore() & 1) {
            int pts = (int)(float)value;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB0) += pts;
        }
    }
    ScoreComboPostB((CScoreCombo *)(victim + 0x11F4));
    int value = g_takedownDeniedPoints;
    if (SessionScoring()->CountsScore() & 1) {
        int pts = (int)(float)value;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB0) += pts;
    }
    RawAt<bool>(p, 0x5E5) = false;
    RawAt<bool>(p, 0x5E6) = false;
}

// FUNCTION: 0x00194200 ?IsAheadOf@CRaceProgress@@QBE_NPBU1@@Z
// Whether this racer is ahead of `b`: finished racers first (by the order they finished in), then racers with flag +0x19A8,
// then lap, split and the place within the split, at last the slot number.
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

// FUNCTION: 0x00197ea0 ConfirmGrinding
// Registers a rear-end hit of racer a on racer b when both go at least 40 mph.
bool ConfirmGrinding(CRacer *a, CRacer *b)
{
    if (RawAt<int>(a, 0x134C) == 3 || RawAt<int>(b, 0x134C) == 3)
        return false;
    if (RawAt<float>(g_slotCars[RawAt<signed char>(a, 0x19BC)].car, 0xBC) * g_k38994C < 40.0f)      // mph; must be a literal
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

// FUNCTION: 0x001986a0 ?SetFinished@CRaceProgress@@QAEXH@Z
// Ends the racer's race for `reason` (1 = finished, 2/3 = out: the time becomes "none"). In a crash event
// (probably what IsCrashMode tests) it also chooses the medal (+0x78: 2 the best, 4 none) for the total at +0x98.
void CRaceProgress::SetFinished(int reason)
{
    RawAt < int > (this, 8) = reason;
    state = 3;
    if (g_game.IsCrashMode() && !g_64B30C)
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
    if (g_game.IsCrashMode()) {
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

#include "debug/entitymgr.h"
extern float g_boostStartBoost;                      // 0x003F73F8 (50.0)
extern int   g_boostStartPoints;                     // 0x003F743C (50)
void ScoreComboExpire(CScoreCombo *combo);      // 0x1991B0

struct SComboSlot { float a; int b; unsigned c[6]; };   // one 0x20-byte history entry

// FUNCTION: 0x001991f0
// Clears the combo state: history table back to -1 and every timer disarmed. Returns `combo`.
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
// Awards a Boost Start: boost, points (when the mode scores) and the pending message 0x79. ("Shunt" in our names is wrong:
// g_boostStartBoost and g_boostStartPoints are registered as the Boost Start values.)
void ScoreShuntAward(CRaceProgress *p)
{
    if (p->state != 3) {
        p->boostBar.Add(g_boostStartBoost);
        int pts = g_boostStartPoints;
        if ((*(ISessionScoring * *)((char *)g_session + 0x1B8))->CountsScore() & 1) {
            int n = (int)(float) pts;
            int *pb = (int *)(0xB8 + (char *)p);
            int *pa = (int *)((char *)p + 0x4C);
            *pa += n;
            *pb += n;
        }
        pts = g_boostStartPoints;
        if (!g_game.IsCrashMode()) {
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

// The per-racer award tracker at racer+0x13D8: the last hit on this racer. Credit (0x1994D0, combo.cpp) reads it for the
// takedown kind.
struct CAwardTracker
{
    bool  m_byRacer;                    // +0x00 the hit came from a racer (signature takedown zones)
    bool  m_byTraffic;                  // +0x01 the hit came from a traffic car (m_08 = its driver record)
    char  m_pad02[0x08 - 0x02];
    char *m_08;                         // +0x08 the hitter (CB3TrafficVehicle record when m_byTraffic)

    void Credit(CScoreCombo *combo, CRacer *racer, unsigned char flagA, unsigned char flagB);
};

// FUNCTION: 0x00198e60
// Registers a takedown of `victim` by `p`'s racer: marks the contact, counts it (+0x68), moves the medal (+0x74) up by the
// event's levels and credits the award. Returns false if the victim was already taken down.
bool ScoreTakedown(CRacer *victim, CRaceProgress *p)
{
    CAwardTracker *tracker = 0;
    if (RacerNoAwards(victim))
        tracker = (CAwardTracker *)((char *)victim + 0x13D8);
    if (!RawAt<bool>(victim, 0x15D6)) {
        RawAt<CRacer *>(victim, 0x15DC) = RawAt<CRacer *>(p, 0xC8);
        RawAt<bool>(victim, 0x15D6) = true;
        RawAt<bool>(victim, 0x15D7) = true;
        // ONLY-MATCHING: the time through a reference, the count through a volatile read, and the equal arms on `i` below.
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
    int   finishReason;
    float time, distanceDriven;
    int   lap, lapsCompleted;
    float best[9];              // +0x1C..0x3C FLT_MAX
    int   bestLap;
    int   awardedRank;            // +0x44
    float rankAwardTime;
    int   points;
    float m50[6];
    int   takedowns, m6c, lapTimeMedal, takedownMedal, crashMedal, lapTimeTargets, takedownTargets, crashDamage, m88, crashMultiplier, cashBonus;
    bool  crashPickups, scoreStolen;
    short pad96;
    int   crashTotal, crashes;
    bool  finished, retired, playerFinished;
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
    finishReason = 0;
    time = 0.0f;
    distanceDriven = 0.0f;
    lapsCompleted = 0;
    id2 = -1;
    lap = -1;
    for (int i = 0; i < 9; i++)
        best[i] = FLT_MAX;
    bestLap = -1;
    awardedRank = g_raceState.numRacers;
    rankAwardTime = -1.0f;
    points = 0;
    for (int i = 0; i < 6; i++)
        m50[i] = 0.0f;
    takedowns = 0;
    m6c = 0;
    lapTimeMedal = 4;
    takedownMedal = 4;
    crashMedal = 4;
    lapTimeTargets = 0;
    takedownTargets = 0;
    crashDamage = -1;
    m88 = -1;
    crashMultiplier = 0;
    cashBonus = 0;
    crashPickups = false;
    scoreStolen = false;
    crashTotal = 0;
    crashes = 0;
    finished = false;
    retired = false;
    playerFinished = false;
    for (int i = 0; i < 7; i++)
        mac[i] = 0;
    return true;
}

// FUNCTION: 0x00199080
// Per-frame upkeep of a combo: expires the shown award, the combo kinds and the timed marks.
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
// The timed award ran out, so (unless a higher award is showing) post the message held in +0x140 with value 0 and
// mask -1, then set +0x140 to 0xD1 (none) and the +0x144 timer to -1.
void ScoreComboExpire(CScoreCombo *c)
{
    if (c->m_award <= 0x93) {
        int msg = RawAt<int>(c, 0x140);
        c->Post(msg, 0, -1, false);
        RawAt<int>(c, 0x140) = 0xD1;
        RawAt<float>(c, 0x144) = -1.0f;
    }
}
void ScoreCrashEscapeAward(CScoreCombo *combo, int idx);

#include "core/vec4.h"
#include "fx/fxtypes.h"
#include "audio/sfxplayer.h"
#include "gamemodes/offlinemodes.h"

extern float g_carClearWaitTime;                  // 0x003F7400 (1.0)
extern float g_grindBoostRate;                  // 0x003F75CC (15.0)
extern int   g_grindPoints[];                   // 0x003F74D8
// 0x0019A050
void __stdcall ScoreComboStep(CScoreCombo *combo, int a, CRacer *victim, int value, int event);

// The game-mode object at g_session+0x1B8 as the replay-link code sees it (slots 37 and 40).
class ISessionReplay
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType();
    virtual int  ReplayType();                  // slot 37 (+0x94)
    virtual void IsTurnBased();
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

// ONLY-MATCHING: the world's racer slots seen as a member whose inner offset (+0x4D8) equals the takedown times' offset in
// CRaceProgress; only then does the compiler walk both arrays with one pointer.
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
// Pays out the takedowns against every racer whose window has closed, or that were confirmed (+0x4F0). Must stay: the plain
// for loop with a pointer to the current time, and the victim read through CWorldRaceView4D8.
void __stdcall CalculateScoreForTakedowns(CRaceProgress *p)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        float *t = &RawAt<float>(p, 0x4D8 + i * 4);
        if (*t >= 0.0f) {
            if (p->time >= *t + g_carClearWaitTime || RawAt<bool>(p, 0x4F0 + i)) {
                if (!RawAt<bool>(RacerOf(p), 0x18FA) || RawAt<bool>(p, 0x4F0 + i)) {
                    CRacer *victim = ((CWorldRaceView4D8 *)&g_world)->race.racers[i];
                    if (ScoreTakedown(victim, p)) {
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
// Per-frame step of grinding against another car (g_grindBoostRate and g_grindPoints are the Grinding values): feeds the
// threshold tracker and the boost bar, and pays the points out when it is over. An AI racer that is ground long enough is
// pushed away and starts to crash. The volatile read of g_frameTime must stay (ONLY-MATCHING).
void Func_197260(CRaceProgress *p)
{
    if (RawAt<bool>(p, 0x5E4)) {
        float t = g_frameTime + RawAt<float>(p, 0x5C4);
        CThresholdTracker *streak = (CThresholdTracker *)((char *)p + 0x5C4);
        ThresholdUpdate(streak, t);
        p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_grindBoostRate);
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
                car->FireAirRamWithDirection(4, 0.25f, RawAt<char *>(car, 0x204) + 0x10);
            else
                car->FireAirRamWithDirection(8, 0.25f, RawAt<char *>(car, 0x204) + 0x10);
            CrashStartCall(g_64ACE8, car, RawAt<signed char>(RawAt<CRacer *>(p, 0x5E0), 0x19BC), 0, 0);
        }
    } else if (RawAt<bool>(p, 0x5D4)) {
        int s = RawAt<signed char>(p, 0x5D5);
        if (s != -1)
            ScoreComboStep((CScoreCombo *)((char *)p + 0x124), 1, RawAt<CRacer *>(p, 0x5E0), g_grindPoints[s], s);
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
// opponent, and flags it for the network.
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
// and flags it for the network.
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

// CarsMeeting's third argument is never read, yet the game's callers pass it. It must be a one-int struct passed by value
// (SMeetArg, score/scoreprogress.h): the compiler would drop a plain int.

// The orientation matrix (four CVec4 rows, position in row 3) of a car.
static __forceinline CVec4 *CarMatrix(CCarEntity *car) { return RawAt<CVec4 *>(car, 0x204); }

// FUNCTION: 0x00197f90 CarsMeeting
// How two cars meet, from their orientation matrices: 1 = head-on and close (plays the cue),
// 2/3 = side on, running opposite/parallel, 0 = neither.
int CarsMeeting(CCarEntity *b, CCarEntity *a, SMeetArg arg)
{
    float ang = AngleBetween(&CarMatrix(b)[2], &CarMatrix(a)[2]);
    if (45.0f > ang) {
        CVec4 diff;
        diff.v = _mm_sub_ps(CarMatrix(a)[3].v, CarMatrix(b)[3].v);
        if (g_k3A7964 > AngleBetween(&diff, &CarMatrix(b)[2])) {
            g_sfx.PlayShuntAtCar(a, b);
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
        static float s_parallelAngle = 25.0f;   // 0x0041A798
        if (s_parallelAngle > deg || deg > 180.0f - s_parallelAngle) {
            MATCH_VOLATILE union { float f;   // MATCH_VOLATILE: the sign bits must go through memory (ONLY-MATCHING)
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

// FUNCTION: 0x00198250 ?SwapStolenScores@CRacerEndBlock@@QAE_N_NPAUCRacer@@@Z
// Swaps the end-of-race block of the two racers when the session links replays.
bool CRacerEndBlock::SwapStolenScores(bool force, CRacer *racer)
{
    if (!SessionReplay()->IsReplayLike())
        return false;
    CRacerEndBlock *other = (CRacerEndBlock *)((char *)g_raceState.racers[racer->progress.slot == 0] + 0x16D0);
    if (SessionReplay()->ReplayType() != 4 || force || RawAt < char > (SessionReplay(), 0x73)) {
        if (other->finishReason) {
            if (scoreStolen || other->scoreStolen) {
                int t = crashDamage;
                crashDamage = other->crashDamage;
                other->crashDamage = t;
                t = cashBonus;
                cashBonus = other->cashBonus;
                other->cashBonus = t;
                unsigned long c = crashPickups;
                crashPickups = other->crashPickups;
                other->crashPickups = c;
                t = crashMultiplier;
                crashMultiplier = other->crashMultiplier;
                other->crashMultiplier = t;
                t = crashTotal;
                crashTotal = other->crashTotal;
                other->crashTotal = t;
                bool c2 = scoreStolen;
                scoreStolen = other->scoreStolen;
                other->scoreStolen = c2;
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
        e->crashMultiplier = 1;
        break;
    case 6:
        e->crashMultiplier = 4;
        break;
    case 5:
        e->crashMultiplier = 2;
        break;
    case 4:
        e->crashMultiplier = -2;
        break;
    }
}

// BreakerKind with an empty partner (expanded in the single-racer path).
static __forceinline int SoloBreakerKind(unsigned char a)
{
    if (a & 1)
        return 4;
    if (((CB3CrashScore *)&g_breakerState)->m_cooperative)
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
// Fills the Crash Breaker part of the end-of-race block (shares, award total, flags, scale) of this
// progress object and, in a linked session, of the other racer's, then swaps via SwapStolenScores. The gotos must stay.
void ProgressReplayHook(CRaceProgress *p)
{
    CRacerEndBlock *e = (CRacerEndBlock *)p;
    CRacer *car = RawAt<CRacer *>(p, 0xC8);
    int slot = car->progress.slot;
    CB3CrashScore *bs = (CB3CrashScore *)&g_breakerState;
    if (car->progress.kind != 2) {
        e->scoreStolen = bs->m_scoreStealer;
        CBreakerState *st = &g_breakerState;
        e->crashDamage = BreakerSlotShare(st, slot);
        e->cashBonus = st->AwardTotal(slot);
        unsigned char f = 0;
        if (bs->m_multiplierPickups[slot][0])
            f = 1;
        if (bs->m_multiplierPickups[slot][1])
            f |= 2;
        if (bs->m_multiplierPickups[slot][2])
            f |= 4;
        if (bs->m_scoreStealer)
            f |= 8;
        e->crashPickups = f;
    }
    if (g_session && RawAt<ISessionReplay *>(g_session, 0x1B8) && SessionReplay()->IsLinked()) {
        CRacer *oc = g_raceState.racers[slot == 0];
        CRacerEndBlock *o = (CRacerEndBlock *)((char *)oc + 0x16D0);
        if (o->finishReason != 0) {
            SetBreakerMode(e, BreakerKind(&g_breakerState, e->crashPickups, o->crashPickups));
            e->crashTotal = BreakerScale(e->crashDamage, e->cashBonus, e->crashMultiplier);
            SetBreakerMode(o, BreakerKind(&g_breakerState, o->crashPickups, e->crashPickups));
            o->crashTotal = BreakerScale(o->crashDamage, o->cashBonus, o->crashMultiplier);
            if (g_fe_5A3759)
                goto done;
            goto swap;
        } else {
            e->crashMultiplier = 0;
            e->crashTotal = 0;
        }
    } else {
        SetBreakerMode(e, SoloBreakerKind(e->crashPickups));
        e->crashTotal = ScaleInline(e->cashBonus, e->crashMultiplier, e->crashDamage);
        if (!g_fe_5A3759 && (SessionReplay()->IsLinked() || SessionReplay()->IsReplayLike())) {
        swap:
            e->SwapStolenScores(false, RawAt<CRacer *>(p, 0xC8));
        }
    }
done:
    e->pad88 = BreakerPlayedCount(&g_breakerState, RawAt<CRacer *>(p, 0xC8)->progress.slot);
}

extern float g_oncomingMinSpeed;               // 0x003F73A8 (30.0)
extern float g_oncomingMinDistance;                // 0x003F73AC (10.0)
extern float g_oncomingBoostRate;              // 0x003F73B0 (0.3)
extern float g_driftMinSpeed;                  // 0x003F73B4 (30.0)
extern float g_driftMinDistance;                   // 0x003F73B8 (10.0)
extern float g_driftBoostRate;                 // 0x003F73BC (1.0)
extern int   g_oncomingAwards[];               // 0x003F74A0 (indexed by level; 100...)
extern int   g_driftAwards[];                  // 0x003F74B0

// RawAt is an out-of-line call under inline_depth(0): use a macro here.
#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))
#pragma inline_depth(0)

// FUNCTION: 0x00196be0 ?CalculateScoreForOncoming@@YAXPAUCRaceProgress@@M@Z
// Per-frame Oncoming tracking: while the car qualifies the tracker accumulates (`dt` is a distance in metres) and feeds the
// boost bar; when it ends the pending award is paid out (points when the mode scores, and message 0x73).
// Must stay here and in Drift and Air below: the +0x134 store through its own pointer, and the flag as `? 1 : 0`.
void CalculateScoreForOncoming(CRaceProgress *p, float dt)
{
    CRacer *car = RAWF(CRacer *, p, 0xC8);
    RAWF(bool, p, 0x384) = (RAWF(bool, car, 0x18fc) && RAWF(float, car, 0x64) * g_k38994C >= g_oncomingMinSpeed) ? 1 : 0;
    if (RAWF(bool, p, 0x384)) {
        float *tr = &RAWF(float, p, 0x374);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_oncomingMinDistance) {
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
            if (!g_game.IsCrashMode()) {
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

#pragma inline_depth()

#pragma inline_depth(0)
// FUNCTION: 0x00196e10 ?CalculateScoreForDrift@@YAXPAUCRaceProgress@@M@Z
// Per-frame Drift tracking, the same as CalculateScoreForOncoming (message 0x71).
void CalculateScoreForDrift(CRaceProgress *p, float dt)
{
    CRacer *car = RAWF(CRacer *, p, 0xC8);
    RAWF(bool, p, 0x3a0) = (RAWF(bool, car, 0x10c2) && RAWF(float, car, 0x64) * g_k38994C >= g_driftMinSpeed) ? 1 : 0;
    if (RAWF(bool, p, 0x3a0)) {
        float *tr = &RAWF(float, p, 0x390);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_driftMinDistance) {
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
            if (!g_game.IsCrashMode()) {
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

extern float g_airMinDistance;        // 0x003F73A0 (5.0) air: tracker value before boost is paid
extern float g_airBoostRate;        // 0x003F73A4 (2.0) air: boost per unit
extern int   g_airAwards[];      // 0x003F7490 (100, 250, 500, 1000) air award points by level
extern int   g_rumbleAirBigAirJoltType0Samll1Large;       // 0x004A1CA8
extern float g_rumbleAirBigAirFadeTimeS;                  // 0x004A1CAC
extern float g_rumbleAirBigAirBaseJoltAmount00To10;       // 0x003C8454
extern float g_rumbleAirBigAirJoltTimeS;                  // 0x003C8458

#pragma inline_depth()

#pragma inline_depth(0)
// FUNCTION: 0x00196940 ?CalculateScoreForAir@@YAXPAUCRaceProgress@@M@Z
// Per-frame air tracking, like CalculateScoreForOncoming: while the racer is airborne (+0x10C0) the
// tracker +0x358 accumulates and, past g_airMinDistance, feeds the boost bar; on landing the level's
// points are paid (message 0x72) and a human player's pad gets the big-air jolt.
void CalculateScoreForAir(CRaceProgress *p, float dt)
{
    RAWF(bool, p, 0x368) = RAWF(bool, RAWF(CRacer *, p, 0xC8), 0x10C0);
    if (RAWF(bool, p, 0x368)) {
        float *tr = &RAWF(float, p, 0x358);
        CThresholdTracker *t = ThresholdUpdate((CThresholdTracker *)tr, *tr + dt);
        if (t->value > g_airMinDistance) {
            if (RAWF(bool, p, 0x3c8))
                p->boostBar.Add(g_airBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_airBoostRate);
            RAWF(bool, p, 0x3c8) = true;
        }
        return;
    }
    if (RAWF(bool, p, 0x3c8)) {
        if (RAWF(signed char, p, 0x369) >= 0) {
            int pts = g_airAwards[RAWF(signed char, p, 0x369)];
            if ((*(ISessionScoring **)((char *)g_session + 0x1B8))->CountsScore() & 1) {
                int n = (int)(float)pts;
                int *pa = (int *)((char *)p + 0x4C);
                *pa += n;
                int *pb = (int *)((char *)p + 0xB8);
                *pb += n;
            }
            pts = g_airAwards[RAWF(signed char, p, 0x369)];
            if (!g_game.IsCrashMode()) {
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
        CRaceProgress *air = p;         // ONLY-MATCHING: a second pointer for the next line's add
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

// FUNCTION: 0x001987a0
// Pays out Trading Paint between the cars a and b: award and boost for `a`'s racer, boost for `b`'s too unless they met
// head-on; an AI racer that trades paint with a human flashes its lights. `flag` is never read; it and `m` must stay
// one-member structs passed by value.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg m, SMeetFlag flag)
{
    CRaceProgress *pa = &RawAt<CRacer *>(a, 0x13F4)->progress;
    CRaceProgress *pb = &RawAt<CRacer *>(b, 0x13F4)->progress;
    bool head = CarsMeeting((CCarEntity *)a, (CCarEntity *)b, m) == 1;
    int unit = g_tradePoints;
    CRacer *rb = RawAt<CRacer *>(b, 0x13F4);
    char *combo = (char *)pa + 0x124;
    int points = unit;
    // ONLY-MATCHING: the volatile store of kind and the volatile read of points.
    int kind;
    *(MATCH_VOLATILE int *)&kind = 4;
    if (!head)
        kind = 3;
    int total = RawAt<bool>(RawAt<CRacer *>(combo, 0x148), 0x11EE)
        ? *(MATCH_VOLATILE int *)&points + g_tradePointsBonus : points;
    ScoreComboStep((CScoreCombo *)combo, kind, rb, total, 0);
    float boost = g_tradeBoost;
    if (!g_game.IsCrashMode()) {
        float v = (RawAt<float>(pa, 0x118) + RawAt<float>(pa, 0x114)) * boost;
        if (g_session && RawAt<ISessionScoring *>(g_session, 0x1B8))
            v *= RawAt<ISessionScoring *>(g_session, 0x1B8)->ScoreScale();
        // The end of CBoostBar::Add (0x17A530). Must go through a bar pointer, not through raw offsets.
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

// ---- Tailgating (0x1959A0) and its tuning ---------------------------------------------------------
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
extern float g_tailgateMaxDistance;        // 0x003F75B4 (15.0) tailgating: maximum distance (m)
extern float g_tailgateConeAngle;        // 0x003F75BC (15.0) tailgating: maximum angle off the car ahead (deg)
extern float g_tailgateBoostRate;        // 0x003F75C0 (15.0) tailgating: boost per second
extern float g_tailgateMinTime;        // 0x003F75C4 (0.5) tailgating: time behind before boost is paid (s)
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

// FUNCTION: 0x001959a0 ?DetectAndScoreTailgating@@
// The nearest other racer ahead (1.5..15 m, faster than 60 mph, within 15 deg of its heading). Staying behind
// the same one for 0.5 s pays boost dt*15 a frame (CBoostBar::Add); an AI tailgater flashes its lights (the
// inlined CAIBehaviour::StartFlash), a player marks the car ahead (+0x1688). Switching targets (0.3 s after the
// last switch) pays the tailgate award (0x199460) and restarts the tracker +0x598. The forms `!(limit >= x)` must stay.
void DetectAndScoreTailgating(CRaceProgress *p)
{
    int best = -1;
    float bestDist = g_tailgateMaxDistance;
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
        if (!(g_tailgateConeAngle >= AngleBetween((CVec4 *)(other + 0x30), &d)))
            continue;
        best = i;
        bestDist = dist;
        found = true;
    }
    int cur = TG_(int, 0x5B4);
    if (cur != best) {
        if (p->time > TG_(float, 0x59C) + 0.3f) {
            // ONLY-MATCHING: the game stores a 0 on the stack here and never reads it.
            int unusedZero = 0;
            CONV_EXPOSE(unusedZero);
            if (cur != -1) {
                // ONLY-MATCHING: the test decides nothing (the same pointer or 0).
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
        if (t->value >= g_tailgateMinTime) {
            if (TG_(bool, 0x5A8)) {
                // MATCH_VOLATILE: the frame time must be read first (ONLY-MATCHING, as in 0x197260).
                p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_tailgateBoostRate);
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
                            *(float *)(me + 0x1BC0) = 0.05f;   // must stay before the pattern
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

// ---- 0x192EA0 CB3Score::Prepare --------------------------------
// Called by CVehicleModel's set-up (0x18D707) for each racer's score block (racer+0x10D0): the finished-score record, the
// racer back pointer (+0xC8), the boost bar, the combo, and the score-event slots.
#include "score/boostbar.h"
#include "camera/cameratuning.h"
#include "world/worldenv.h"
#include "gamemodes/gamemode.h"
#include "game/raceobj.h"

struct CB3Score { bool Prepare(int slot); };   // as vehiclemodel.cpp declares it
// The category minima of the score-event slots ("Vt" in the names is wrong: they are floats, not vtables).
extern float g_airMinima[];     // 0x003F7550
extern float g_oncomingMinima[];     // 0x003F7560
extern float g_driftMinima[];     // 0x003F7570
extern float g_scoreEvtVt3A4A0C_[];     // 0x003A4A0C
extern float g_nearMissMinima[];     // 0x003F75A4
extern float g_rubbingMinima[];     // 0x003F758C
extern float g_tailgateMinima[];     // 0x003F7580
extern float g_grindMinima[];     // 0x003F7598

#define S_(T, off) (*(T *)((char *)this + (off)))

// One 0x1C-byte score-event slot: category minima, their number, kind, owner (this score block), time base from +0xC.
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

// The split a road node belongs to and the distance of a split along the course. Must be read through these typed records.
struct SSplitNode { short split; short rest[4]; };                          // CRoadNode's first word
struct SSplitTrack { char pad0[8]; const SSplitNode *nodes; };              // CRoadTrack
struct SSplitSeg { int id; const SSplitTrack *track; };                     // CRoadSeg
struct SSplitDist { float dist; float rest; };                              // g_raceState.splits
static __forceinline int NodeSplitOf(const SSplitSeg *seg, unsigned short node) { return seg->track->nodes[node].split; }
static __forceinline float SplitDist(int i) { return ((const SSplitDist *)g_raceState.splits)[i].dist; }

// FUNCTION: 0x00192EA0 ?Prepare@CB3Score@@
bool CB3Score::Prepare(int slot)
{
    ((CB3FinishedScore *)this)->Prepare((short)slot);
    // ONLY-MATCHING: the test decides nothing (the same pointer or 0).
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
    InitScoreEvt(self, 0x358, g_airMinima, 0, 4);   // +0x358..+0x373
    S_(char, 0x3C8) = 0;
    S_(int, 0x354) = 0;
    InitScoreEvt(self, 0x374, g_oncomingMinima, 1, 4);
    S_(char, 0x3C9) = 0;
    InitScoreEvt(self, 0x390, g_driftMinima, 2, 4);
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
    InitScoreEvt(self, 0x418, g_nearMissMinima, 6, 4);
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
    InitScoreEvt(self, 0x564, g_rubbingMinima, 3, 3);
    S_(int, 0x580) = -1;
    S_(float, 0x584) = -1.0f;
    S_(int, 0x588) = 0;
    S_(float, 0x58C) = -1.0f;
    S_(int, 0x590) = 0;
    S_(int, 0x594) = 0;
    InitScoreEvt(self, 0x598, g_tailgateMinima, 4, 3);
    S_(int, 0x5B4) = -1;
    S_(char, 0x5B8) = 0;
    for (int i = 0; i < 6; i++)              // the met-flags, one byte per opposing slot (RacerMet 0x233)
        S_(char, 0x5B9 + i) = 0;
    S_(char, 0x5BF) = 0;
    S_(float, 0x5C0) = -1.0f;
    InitScoreEvt(self, 0x5C4, g_grindMinima, 5, 3);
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
    // MATCH_VOLATILE on `found`: ONLY-MATCHING.
    int split = NodeSplitOf((const SSplitSeg *)seg, *(MATCH_VOLATILE unsigned short *)&found);
    S_(float, 0x5FC) = SplitDist(g_raceState.numSplits - 1) - SplitDist(split);
    *((char *)g_game.current->mode + 6) = 0;
    return true;
}
#undef S_

// ---- CB3Score::Update (0x1935F0, ScoreUpdate below) and its detectors --------------------------------------------------
#include "vehicle/vehiclesim.h"     // CVehicle::SetForwardSpeed 0x1204C0, ActivateCrashBreaker 0x119C90
#include "ai/aiplanner.h"           // CAIPlanner::Reset 0x179760

struct CB3HUDManager;
extern CB3HUDManager  g_hudManager;                                     // 0x0054F900
void __stdcall HudSetAllStates(CB3HUDManager *hud);              // 0x00053620 (hudmanager.cpp)
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
#define g_scoreRacerCount73A188 IN_OBJECT(g_world, 0x12b788, int *)  // 0x0073A188 (g_raceState+0x04) racers in the race
#define g_scoreNumPlayers731F90 IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90 local player cars
#define g_scorePlayerCars667E90 IN_OBJECT(g_world, 0x59490, char (*)[])  // 0x00667E90 CPlayerCar[2], stride 0x4AD0
#define g_scorePlayerFlows4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 CB3PlayerCameraManager[2], stride 0xC50
#define g_scoreMode4D4B8C IN_OBJECT(g_game, 0x2d9ec, char (*)[])  // 0x004D4B8C the mode object the air bonus is paid in
extern int   g_scoreAirPoints3A4A00[];                  // 0x003A4A00 points per air level

// The flow object and the game mode with only the virtual functions this file calls. Must stay undefined.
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
    virtual float BoostEarnScale();                     // slot 43 (+0xAC), CB3StageLogic::GetBoostEarnScale
};
static inline CMvpScoreMode *ScoreMode() { return RawAt<CMvpScoreMode *>(g_session, 0x1B8); }

#define P_(T, off) (*(T *)(p + (off)))

// Tuning of the detectors below, from Score.cfg (in brackets the values in the game's image):
extern float g_airMinDistance;        // 0x003F73A0 (5.0) air: tracker value before boost is paid
extern float g_airBoostRate;        // 0x003F73A4 (2.0) air: boost per unit
// 0x003F73C0 (2.0) near miss: clearance (m) between the two boxes = g_nearTrafficMargin (traffic/trafficcar.h)
extern float g_nearMissMinSpeed;        // 0x003F73C4 (30.0) near miss: minimum speed (mph)
extern float g_nearMissChainMinSpeed;        // 0x003F73C8 (30.0) near miss: streak ends below this speed (mph)
extern float g_nearMissBoost;        // 0x003F73CC (60.0) near miss: boost per near miss
// g_nearMissChainTime (0x003F73D0, 5.0, declared above): near miss: streak ends this long after the last one (s)
extern int   g_nearMissPoints;        // 0x003F7480 (20) near miss: points per streak count
extern int   g_airAwards[];      // 0x003F7490 (100, 250, 500, 1000) air award points by level
extern int   g_nearMissAwards[];      // 0x003F74E4 (5, 10, 15, 25) near-miss streak award points by level
extern float g_tailgateMaxDistance;        // 0x003F75B4 (15.0) tailgating: maximum distance (m)
extern float g_tailgateConeAngle;        // 0x003F75BC (15.0) tailgating: maximum angle off the car ahead (deg)
extern float g_tailgateBoostRate;        // 0x003F75C0 (15.0) tailgating: boost per second
extern float g_tailgateMinTime;        // 0x003F75C4 (0.5) tailgating: time behind before boost is paid (s)
extern const unsigned g_flashPatterns[16];             // 0x003A2638
extern int   g_nextFlashPattern;                        // 0x004A1E24
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#include "traffic/trafficcar.h"     // g_nearTraffic 0x649A8E, g_numNearTraffic 0x649B3C, g_trafficDrivers 0x625FB0

static inline float MvpMph(float v) { return v * g_k38994C; }   // 0x38994C

// The pending best-award message (+0x254 id, +0x258 points, +0x25C stamp) for a finished streak; the level (+0x429) must be
// read again at the end. inline_depth(0) keeps Max (0x11510) a call, as in the game; that is why the mode is read by a macro.
#pragma inline_depth(0)
#define MVP_SCORE_MODE() (*(CMvpScoreMode **)((char *)g_session + 0x1B8))
static __forceinline void MvpScoreStreakMessage(char *p, int pts, int msg)
{
    if (g_game.IsCrashMode())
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
        ProgressPointsA((CRaceProgress *)p) += n;   // must go through the accessor
        P_(int, 0xB8) += n;
    }
}

// The near-miss test's 2D vector (CGtV2d in the PS2 version, whose symbols list the same operators). Must stay apart from
// core/vec2.h's CVec2, whose 8-byte alignment changes the caller's stack frame. X() / Y() are our own and must be used as
// they are: each inlined call moves the order in which the compiler adds up a sum.
struct SNearVec2
{
    float x, y;

    SNearVec2() {}
    SNearVec2(float ax, float ay) : x(ax), y(ay) {}
    float X() const { return x; }
    float Y() const { return y; }
    SNearVec2 &operator+=(const SNearVec2 &o) { x += o.X(); y += o.Y(); return *this; }
    SNearVec2 &operator*=(float s) { x *= s; y *= s; return *this; }
    SNearVec2 operator+(const SNearVec2 &o) const { SNearVec2 r(x + o.X(), y + o.Y()); return r; }
    SNearVec2 operator-(const SNearVec2 &o) const { SNearVec2 r(x - o.X(), y - o.Y()); return r; }
    SNearVec2 operator*(float s) const { SNearVec2 r(x * s, y * s); return r; }
    float Dot(const SNearVec2 &o) const { return x * o.x + y * o.y; }
    float GetSquaredLength() const { return Dot(*this); }
    float GetLength() const { return Sqrt(GetSquaredLength()); }
};
static __forceinline float DotProduct(const SNearVec2 &a, const SNearVec2 &b) { return a.X() * b.X() + a.Y() * b.Y(); }

// Read-only views of the racer's car (progress+0xC8) and the traffic car, with accessors for the same reason.
struct SNearPoint
{
    union { __m128 v; struct { float x, y, z, w; }; };

    float X() const { return x; }
    float Z() const { return z; }
};
struct SNearMatrix
{
    SNearPoint right, up, at, pos;

    const SNearPoint &GetRight() const { return right; }
    const SNearPoint &GetAt() const { return at; }
    const SNearPoint &GetPos() const { return pos; }
};
struct SNearBox
{
    SNearPoint max, min;                // the model's box in its own space

    const SNearPoint &GetMax() const { return max; }
    const SNearPoint &GetMin() const { return min; }
};
struct SNearModel
{
    char     pad000[0xE80];
    SNearBox box;                       // +0xE80

    const SNearBox &GetBox() const { return box; }
};
struct SNearCar
{
    char              pad00[0x10];
    SNearMatrix       world;            // +0x10
    const SNearModel *model;            // +0x50

    const SNearMatrix &GetMatrix() const { return world; }
};
struct SNearTraffic                     // CB3TrafficVehicle
{
    char              pad00[0x70];
    SNearMatrix       world;            // +0x70
    const SNearModel *model;            // +0xB0

    const SNearMatrix &GetMatrix() const { return world; }
};

// FUNCTION: 0x00195dd0 DetectNormalNearMiss
// 2D (x/z) test of the racer's model box against the traffic car's: within +-4 m of height, and the closest
// corner/edge distance under g_nearTrafficMargin. Must stay: one `centre` for both cars, one `w` for the four edge tests,
// `hi` before `lo` for the racer but not for the traffic car.
bool DetectNormalNearMiss(char *p, char *tc)
{
    const SNearCar *car = P_(const SNearCar *, 0xC8);
    const SNearTraffic *traffic = (const SNearTraffic *)tc;
    CVec4 d4(_mm_sub_ps(traffic->world.pos.v, car->world.pos.v));
    if (d4.y > 4.0f || -4.0f > d4.y)
        return false;
    SNearVec2 centre;                                          // of the racer's box, then of the traffic car's
    SNearVec2 hi(car->model->GetBox().GetMax().X(), car->model->GetBox().GetMax().Z());
    SNearVec2 lo(car->model->GetBox().GetMin().X(), car->model->GetBox().GetMin().Z());
    SNearVec2 ext = hi - lo;
    SNearVec2 half = ext * 0.5f;
    centre = half + lo;
    SNearVec2 A(car->GetMatrix().GetRight().X(), car->GetMatrix().GetRight().Z());      // own axes, scaled to half axes below
    SNearVec2 B(car->GetMatrix().GetAt().X(), car->GetMatrix().GetAt().Z());
    SNearVec2 own(centre.X() * A.X() + centre.Y() * B.X() + car->GetMatrix().GetPos().X(),
        centre.X() * A.Y() + centre.Y() * B.Y() + car->GetMatrix().GetPos().Z());
    A *= half.X();
    B *= half.Y();
    SNearVec2 lo2(traffic->model->GetBox().GetMin().X(), traffic->model->GetBox().GetMin().Z());
    SNearVec2 hi2(traffic->model->GetBox().GetMax().X(), traffic->model->GetBox().GetMax().Z());
    SNearVec2 ext2 = hi2 - lo2;
    SNearVec2 half2 = ext2 * 0.5f;
    centre = half2 + lo2;
    SNearVec2 C(traffic->GetMatrix().GetRight().X(), traffic->GetMatrix().GetRight().Z());      // the traffic car's axes
    SNearVec2 D(traffic->GetMatrix().GetAt().X(), traffic->GetMatrix().GetAt().Z());
    SNearVec2 other(centre.X() * C.X() + centre.Y() * D.X() + traffic->GetMatrix().GetPos().X(),
        centre.X() * C.Y() + centre.Y() * D.Y() + traffic->GetMatrix().GetPos().Z());
    C *= half2.X();
    D *= half2.Y();
    SNearVec2 d = other - own;
    float reach = g_nearTrafficMargin + (half.GetLength() + half2.GetLength());
    if (reach < d.GetLength())
        return false;
    if (0.0f > DotProduct(d, A))                               // own axes towards the traffic car
        A *= -1.0f;
    if (0.0f > DotProduct(d, B))
        B *= -1.0f;
    if (DotProduct(d, C) >= 0.0f)                              // its axes towards us
        C *= -1.0f;
    if (DotProduct(d, D) >= 0.0f)
        D *= -1.0f;
    SNearVec2 v = (C + D) - (A + B);                           // nearest corner to nearest corner
    v += d;
    SNearVec2 w;                                               // from the nearest point of the edge tested (one for all four arms)
    float best = v.GetSquaredLength();
    float e = DotProduct(v, D);
    if (e >= 0.0f) {
        e /= D.GetSquaredLength();
        w = v - D * e;
        float d2 = w.GetSquaredLength();
        if (best > d2)
            best = d2;
    } else {
        float f = DotProduct(v, C);
        if (f >= 0.0f) {
            f /= C.GetSquaredLength();
            w = v - C * f;
            float d2 = w.GetSquaredLength();
            if (best > d2)
                best = d2;
        }
    }
    float g = DotProduct(v, B);
    if (0.0f > g) {
        g /= B.GetSquaredLength();
        w = v - B * g;
        float d2 = w.GetSquaredLength();
        if (best > d2)
            best = d2;
    } else {
        float h = DotProduct(v, A);
        if (0.0f > h) {
            h /= A.GetSquaredLength();
            w = v - A * h;
            float d2 = w.GetSquaredLength();
            if (best > d2)
                best = d2;
        }
    }
    if (g_nearTrafficMargin * g_nearTrafficMargin > best)      // must not be `return a > b;`
        return true;
    return false;
}

// The body of ThresholdUpdate 0x192D20, for the places where the game has it inlined.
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

// FUNCTION: 0x00194ee0 DetectAndScoreNearMiss
// Up to 8 traffic cars seen near (+0x3E8 ids, +0x3F0 last-near times, +0x410 armed flags). A car that was near
// and has been left behind counts one near miss: boost g_nearMissBoost (the inlined CBoostBar::Add, no replay
// test), points count*20, the streak tracker +0x418 steps up its level. The streak ends 5 s after the last one
// or below 30 mph and pays g_nearMissAwards[level] (message 0x74). The gotos must stay.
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
        if (!(mph >= g_nearMissMinSpeed))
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
    if (P_(int, 0x3D0) != 0 && (P_(float, 0x3E0) + g_nearMissChainTime < P_(float, 0xC) || mph < g_nearMissChainMinSpeed)) {
        P_(float, 0x3E4) = P_(float, 0xC);
        P_(int, 0x3D0) = 0;
        signed char lvl = p[0x429];
        if (lvl >= 0) {
            MvpScorePoints(p, g_nearMissAwards[lvl]);
            MvpScoreStreakMessage(p, g_nearMissAwards[(signed char)p[0x429]], 0x74);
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
            float boost = g_nearMissBoost;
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
                CBoostBar *bar = (CBoostBar *)(p + 0xCC);                  // the end of CBoostBar::Add
                bar->m_earned += add;
                bar->m_fill += add;
                if (bar->m_fill > bar->m_size)
                    bar->m_fill = bar->m_size;
            } while (0);
            MvpScorePoints(p, P_(int, 0x3D0) * g_nearMissPoints);
            CThresholdTracker *tr = (CThresholdTracker *)(p + 0x418);     // ThresholdUpdate 0x192D20 inlined
            float v = (float)P_(int, 0x3D0);
            p[0x428] = 1;                                                   // the tracker's +0x10; must be stored through p
            ThresholdUpdateInl(tr, v);
            P_(float, 0x3E0) = P_(float, 0xC);
        }
        if ((signed char)p[0x3E8 + i] != -1 && P_(float, 0x3F0 + i * 4) + 1.0f < P_(float, 0x3DC))
            p[0x3E8 + i] = (char)0xFF;
    }
    P_(float, 0x3DC) = P_(float, 0xC);
}

#define P_(T, off) (*(T *)(p + (off)))

// ---- The rubbing and crash-escape detectors ------------------------------
extern float g_crashEscapeRadius;             // 0x003F73D4 (8.0) crash near miss: corner distance (m)
extern float g_crashEscapeInterval;             // 0x003F73D8 (1.0) crash escape: time after leaving the wreck (s)
extern float g_crashEscapeClearTime;             // 0x003F73DC (3.0) crash escape: time between two escapes of one slot (s)
extern float g_crashEscapeMinSpeed;             // 0x003F73E0 (70.0) crash escape: minimum speed (mph)
extern float g_crashEscapeBoost;             // 0x003F73E4 (120.0) crash escape: boost
extern float g_rubbingMinTime;             // 0x003F73F0 (0.3) rubbing: contact time before it counts (s)
extern float g_rubbingBoost;             // 0x003F73F4 (15.0) rubbing: boost per second
extern float g_maxCrashWaitTimeNoSlam;             // 0x003F7408 (0.5) how long the contact timer is kept after the contact (s)
extern int   g_rubbingAwards[];           // 0x003F74CC (5, 10, 15) rubbing points by grade
#define g_mvpProx64B310 IN_OBJECT(g_world, 0x3c910, unsigned char (*)[])  // 0x0064B310 per-slot near lists (16 ids per slot), counts at +0x60
#define g_mvpSlotCars64B380 IN_OBJECT(g_world, 0x3c980, char (*)[])  // 0x0064B380 racer slot records (0x30 each), car at +0xC
#define g_mvpFlowCars731E90 IN_OBJECT(g_world, 0x123490, char *(*)[])  // 0x00731E90 flow (traffic) cars by id

// False in the modes that pay no boost. Must stay __forceinline.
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
    P_(float, 0x108) += add;    // raw offsets here, not a CBoostBar pointer: must stay
    P_(float, 0x104) += add;
    if (P_(float, 0x104) > P_(float, 0x100))
        P_(float, 0x104) = P_(float, 0x100);
}

// ONLY-MATCHING: like CWorldRaceView4D8 above, with racers[] at the offset (+0x528) of the progress object's contact timers.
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
// (+0x1598 / +0x1690), < 0 = never. The car pointer must be read again at each use.
static __forceinline bool CarHitWithin(const char *prog, int off, float window)
{
    if (0.0f > *(const float *)(*(const char *const *)(prog + 0xC8) + off))
        return false;
    if (*(const float *)(*(const char *const *)(prog + 0xC8) + 0x10DC) > *(const float *)(*(const char *const *)(prog + 0xC8) + off) + window)
        return false;
    return true;
}

// FUNCTION: 0x00194a80 DetectNonSlamTakedowns
// Rubbing against another racer. Per racer i: while the cars touch (+0x55E[i]) and neither slammed the other in the last
// second, the contact timer +0x528[i] (start +0x540[i]) runs; UpdateTakeDownStats below reads it when a racer crashes.
// Past 0.3 s it counts as rubbing i (+0x580 = i): the grade time +0x564 grows, the grade +0x575 steps up the table at
// +0x570, boost 15/s goes into the bar. The first frame without contact pays the grade's points and resets the tracker.
void DetectNonSlamTakedowns(char *p)
{
    bool found = false;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *racer = (char *)((CWorldRaceView *)&g_world)->race.racers[i];
        float *timer = &P_(float, 0x528 + i * 4);
        if (p[0x55E + i]) {
            float win = MaxF(1.0f, 1.0f);    // the game really takes the larger of two equal values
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
                // racer + 0x10D0: racer i's progress object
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
                if (*timer >= g_rubbingMinTime) {
                    found = true;
                    P_(int, 0x580) = i;
                }
            }
        } else if (*timer > 0.0f && P_(float, 0xC) > P_(float, 0x510 + i * 4) + g_maxCrashWaitTimeNoSlam) {
            *timer = 0.0f;
        }
    }
    char *self = p;
    if (found) {
        // ONLY-MATCHING: the copy of p for this block, `old` as a reference, and the volatile reads.
        char *p = self;
        const float &old = P_(float, 0x564);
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
        MvpInlineBoost(p, *(MATCH_VOLATILE float *)&g_frameTime * g_rubbingBoost);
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
                       g_rubbingAwards[grade], grade);
    P_(float, 0x56C) = P_(float, 0x564);
    p[0x576] = p[0x575];
    P_(int, 0x568) = *(int *)(P_(char *, 0x57C) + 0xC);
    P_(float, 0x564) = 0.0f;
    p[0x574] = 0;
    p[0x575] = (char)0xFF;
}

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
// points of both boxes along the headings). Keeps the nearest distance in +0x4A0[idx]. `delta` and `offset` must be reused.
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
    if (dist > g_crashEscapeRadius + 20.0f)
        return false;
    char *ownCar = *(char **)(g_racerSlotObjs64B38C + *(signed char *)(own + 0x19BC) * 0x30);
    CVec4 heading = *(const CVec4 *)(ownCar + 0xC0);
    heading.y = 0.0f;
    heading.Normalise();
    if (0.5f > delta.Dot(heading))
        return false;
    if (g_crashEscapeRadius > dist)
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
    if (g_crashEscapeRadius > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownFront, wreckBack);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownBack, wreckFront);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    delta = Vec4Sub(ownBack, wreckBack);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return MvpCrashNearRecord(p, idx, gap);
    return false;
}

// The game calls CVec4::Length (0x13C10) in the racer loop below (at 0x19560E) and has it inlined in the traffic loop, so
// this wrapper must stay `inline` and noinline.
inline __declspec(noinline) float CrashLengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00195490 DetectAndScoreCrashEscape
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
    if (g_crashEscapeMinSpeed > mph) {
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
        if (!(P_(float, 0xC) > P_(float, 0x458 + idx * 4) + g_crashEscapeClearTime))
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
        if (idx == -1 || !(P_(float, 0xC) > P_(float, 0x458 + idx * 4) + g_crashEscapeClearTime))
            continue;
        const CMatrix *m = *(const CMatrix **)(tc + 0x204);    // must be a local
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
            // MATCH_VOLATILE: `left` must be read again for the sum (ONLY-MATCHING).
            if (left >= 0.0f && P_(float, 0xC) > *(MATCH_VOLATILE float *)&g_crashEscapeInterval + left) {
                left = -1.0f;
                P_(float, 0x458 + i * 4) = P_(float, 0xC);
                P_(int, 0x434)++;
                MvpInlineBoost(p, g_crashEscapeBoost);
                ScoreCrashEscapeAward((CScoreCombo *)(p + 0x124), i);
                P_(int, 0x470 + i * 4) = 0;
                P_(float, 0x488 + i * 4) = -1.0f;
                P_(float, 0x4A0 + i * 4) = -1.0f;
            }
        }
        p[0x438 + i] = isNear[i];
    }
}

// ONLY-MATCHING: ScoreUpdate must call these four through __forceinline wrappers; called straight, they and the functions
// below them get other calling conventions in the whole program.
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

static __forceinline void ScoreCarCue(CVehicle *car)
{
    car->ActivateCrashBreaker();
}

#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))
// CScoreCombo::Post for the air award, expanded in place: like PostHere below, with the "counts score" bit alone, and
// the award's level stored behind it.
static __forceinline void PostAir(CScoreCombo *combo, int msg, int points, bool force, const signed char &level)
{
    if (g_game.IsCrashMode())
        return;
    if (combo->m_award > msg) {
        if (RawAt<CB3StageLogic *>(g_session, 0x1B8)->GetScoreModeFlags() & 1)      // must be g_session here, not g_game.current (the same variable)
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_11 = force;
        if (!RAWF(char, combo->m_racer, 0x18FA) || force) {    // RacerNoAwards
            if (!(RawAt<CB3StageLogic *>(g_session, 0x1B8)->GetScoreModeFlags() & 1))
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

// FUNCTION: 0x001935f0 ?ScoreUpdate@@
// The score of one racer, once a frame. The start: state +0x27C 0 (on the grid, countdown) / 1 (rolling start) / 2 (racing),
// start time +0x280 against the world clock, race time +0xC. While the racer drives, all the detectors above run; while it
// is crashed (racer +0x18FA / +0x18FB) their trackers are cleared instead. Then the way driven, facing backwards (+0x2C0),
// laps gained or lost over the start line (+0x350), the boost bar and the award for speed over 120 mph while boosting.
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
    if (g_game.IsCrashMode()) {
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
                ((CVehicle *)obj)->SetForwardSpeed(kr50MilesPerHour);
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
    // ONLY-MATCHING: canRetire decides nothing here, both arms are the same value.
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
            // ONLY-MATCHING: does the same as the plain loop below.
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
            DetectNonSlamTakedowns(p);                     // 0x194A80
            DetectAndScoreNearMiss(p);                          // 0x194EE0
            DetectAndScoreCrashEscape(p);                       // 0x195490
            DetectAndScoreTailgating(progress);                 // 0x1959A0
            ScoreWindowAwards(progress);
            Func_197260(progress);
            ScorePositionAwards(progress);
            CalculateScoreForAir(progress, len);
            CalculateScoreForOncoming(progress, len);
            CalculateScoreForDrift(progress, len);
            CalculateScoreForTakedowns(progress);
            // the chain of prop hits ends "Prop Hit Chain time" after the last one
            if (P_(float, 0xC) > P_(float, 0x58C) + g_propHitChainTime)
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
            // MATCH_VOLATILE: the frame time must be read first (ONLY-MATCHING, as in 0x1959A0)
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

// ---- The end of a lap ----
#include "core/maths.h"
extern float g_lapAwardBoostA;          // 0x003F7424 (120.0) boost of the lap award at +0x2D4
extern int   g_lapAwardPointsA;         // 0x003F7468 (500)
extern float g_lapAwardBoostB;          // 0x003F7428 (240.0) boost of the lap award at +0x2D6
extern int   g_lapAwardPointsB;         // 0x003F747C (1000)
extern int   g_lapLeadPoints;           // 0x003F7484 (250) leading at the end of a lap (message 0x76)
#define g_mode4D4BD8 IN_OBJECT(g_game, 0x2da38, CB3StageLogic *)  // 0x004D4BD8 the single race's second rules object

// One lap award (0x77 Perfect Lap, 0x78 Burnout Lap): a boost, points when the mode scores, and the message.
static __forceinline void LapAward(CRaceProgress *p, float boost, const int *points, int msg)
{
    p->boostBar.Add(boost);
    int v = *points;
    if (g_game.current->mode->GetScoreModeFlags() & 1) {
        int pts = (int)(float)v;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB8) += pts;
    }
    ((CScoreCombo *)((char *)p + 0x124))->Post(msg, *points, 1, false);
}

// FUNCTION: 0x00194600 ?ScoreLapEvent@@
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
        if (!(g_game.IsCrashMode() && ((char *)RacerOf(p))[0x18FA])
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
               && !g_game.current->mode->IsRoadRage() && !g_fe_5A3759) {
        int v = g_lapLeadPoints;
        if (g_game.current->mode->GetScoreModeFlags()) {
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
    g_game.current->mode->OnRaceCarStartNewLap((CRacer *)RacerOf(p));
}

// ---- Slams ----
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
extern float g_slamBoost;        // 0x003F73EC (.data, 360): added to the slam counters' totals
extern int   g_slamPoints[4];           // 0x003F7448 (.data, 20 x4): combo points by meeting kind (CarsMeeting)
extern int   g_superSlamPoints[4];       // 0x003F7458 (.data, 30 x4): the same for a "weak" victim
// g_tradePointsBonus 0x3F7444 (added when the attacker's flag +0x11EE is set) and the AI headlight-flash
// patterns g_flashPatterns 0x3A2638 / g_nextFlashPattern 0x4A1E24 are declared above.

static inline char *SlotRacer(CSlotCar *c) { return RawAt<char *>(c, 0x13F4); }
// The flow object of a player index. Must be asked for in each arm below, without a shared local.
static __forceinline CSlamFlowView *FlowOf(int i) { return (CSlamFlowView *)&g_playerFlows[i]; }

// The HUD message and sound cue of one human player's racer.
static __forceinline void SlamAnnounce(CSlotCar *who, int kindFlag, int kindSide, const CVec4 &pos, CSlotCar *mine,
                                       CSlotCar *other, bool flag)
{
    if (RawAt<int>(SlotRacer(who), 0x1920) == 0) {
        if (flag) {
            FlowOf(RawAt<int>(SlotRacer(who), 0x27D0))->ShowSlam(kindFlag, 0);
            g_sfx.PlayShunt(pos, (CCarEntity *)mine, (CCarEntity *)other);
        } else {
            FlowOf(RawAt<int>(SlotRacer(who), 0x27D0))->ShowSlam(kindSide, (char *)other + 0x153C);
            g_sfx.PlaySlam(pos, (CCarEntity *)mine, (CCarEntity *)other);
        }
    }
}

// FUNCTION: 0x001989a0 SlamImpl
// A slam by `other` (the attacker, slot 25 kinds 5/6 via Func_197BE0) on `mine` (the victim): each human player
// gets the HUD message and the sound cue (0x140480 when flag, else 0x140610 with the hit side). The attacker's
// combo gets kind 5 with points by how the cars met (more if the victim was weak: just hit, slow or flagged),
// its slam counters and boost (the bar's unit over its segment count, scaled by +0x11E4/+0x11E8 and the mode,
// capped at +0x11D0) grow; the victim's boost shrinks by the same unit. Each records the other and the time
// (+0x16BC/+0x16C0, read by the takedown detectors). An AI victim of a human gets angrier (+0x23E0) and may
// start a headlight flash (+0x1BBC..+0x1BC8, the pattern from g_flashPatterns). `arg` carries a float (the anger per slam).
// Must stay: SlotRacer() asked for again at each use, and the order of the reads and stores.
bool SlamImpl(CSlotCar *other, CSlotCar *mine, int arg, bool flag)
{
    float s = *(float *)&arg;
    CVec4 pos;
    pos.v = RawAt<CVec4>(SlotRacer(other), 0x40).v;
    char *rO = SlotRacer(other);
    char *pM = SlotRacer(mine) + 0x10D0;
    SlamAnnounce(other, 1, 4, pos, mine, other, flag);
    SlamAnnounce(mine, 2, 3, pos, mine, other, flag);
    float pts = g_slamBoost;
    bool weak = false;
    if (RawAt<char>(SlotRacer(mine), 0x18FB) || RawAt<float>(pM, 0x340) + 3.0f > RawAt<float>(pM, 0xC)
        || 70.0f > RawAt<float>(mine, 0xBC) * g_k38994C)
        weak = true;
    int kind = CarsMeeting((CCarEntity *)other, (CCarEntity *)mine, MeetArg(arg));
    char *rMine = SlotRacer(mine);
    char *combo = rO + 0x11F4;
    RawAt<bool>(combo, 4) = weak;
    RawAt<int>(combo, 0) = kind;
    char bonus = RawAt<char>(RawAt<char *>(combo, 0x148), 0x11EE);
    RawAt<char>(combo, 5) = bonus;
    int points = weak ? g_superSlamPoints[kind] : g_slamPoints[kind];
    if (bonus)
        points += g_tradePointsBonus;
    ScoreComboStep((CScoreCombo *)combo, 5, (CRacer *)rMine, points, -1);
    // the three values must be read before the first store
    int given = RawAt<int>(rO, 0x1174);
    float total = RawAt<float>(rO, 0x1588) + pts;
    float when = RawAt<float>(rO, 0x10DC);
    RawAt<int>(rO, 0x1174) = given + 1;
    RawAt<float>(rO, 0x1588) = total;
    RawAt<float>(rO, 0x158C) = when;
    RawAt<bool>(rO, 0x159C) = flag;
    float fill = g_boostBarSizes[0] / (float)(RawAt<int>(rO, 0x11CC) + 1);
    if (!g_game.IsCrashMode()) {
        fill = (RawAt<float>(rO, 0x11E8) + RawAt<float>(rO, 0x11E4)) * fill;
        if (g_session) {
            CB3StageLogic *mode = RawAt<CB3StageLogic *>(g_session, 0x1B8);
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
    // the victim's "slammed" tally; must be written through one pointer
    struct SSlamTally { int count; float total; float when; bool flag; };
    SSlamTally *tally = (SSlamTally *)(pM + 0x4C0);
    int slammed = tally->count;
    // ONLY-MATCHING: the victim's race time (pM + 0xC) read through the tally pointer, before the stores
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

// The combo tables ScoreComboStep (0x19A050) reads (messages and points; indexed from Min(count, 2) + kind * 2,
// kind 2..4, so the bases sit before the first used entry).
extern const unsigned char g_comboRepeatMsg[];      // 0x003A4AF0 (repeat combo messages 0x65..0x68)
extern const unsigned char g_comboRepeatMsgSlam[];  // 0x003A4AFC (the same after a slam: 0x69..0x70)
extern int g_comboRepeatPoints[];                   // 0x003F75DC (20/30)
extern int g_comboRepeatPointsSlam[];               // 0x003F7604 (40/50/30)
extern const unsigned char g_comboEventMsg[];       // 0x003A4B04 (event + kind * 3; 0x40 = head-on Trading Paint)
extern const unsigned char g_slamMsgOwn[];          // 0x003A4B18 (slam kind * 4 + weak + bonus * 2)
extern const unsigned char g_slamMsgVictim[];       // 0x003A4B28 (the victim's message for the same slam)

extern float g_takedownContactMin;      // 0x003F740C (0.5): contact time with a rival that counts for a takedown
#define g_racerSlots73A1A8 IN_OBJECT(g_world, 0x12b7a8, char (*)[])  // 0x0073A1A8 racer pointers
#define g_scoreRacerCount73A19C IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
#define g_scoreNumPlayers731F90 IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90 local player cars
#define g_scorePlayerCars667E90 IN_OBJECT(g_world, 0x59490, char (*)[])  // 0x00667E90 CPlayerCar[2], stride 0x4AD0

// Credit a crash of the racer owning `progress` to every rival that had it in contact (the contact timer
// +0x528[i] over 0.5 s) or was tailgating it (+0x5B8 = a player tailgates this racer; a Psyche Out), within 160 m:
// the rival's "took down slot s" time +0x15A8[s] and flags +0x15C0 (aftertouch) / +0x15C6 (Psyche Out).
// The racer that last slammed it (+0x5EC within a second of +0x5F0) gets the same, and the crash record's other racer
// (+0xC) when it is a local human.
// The game reads player-car+0x4AC5 even when the slot is out of range (null + 0x4AC5).

// ONLY-MATCHING: a copy of vec4.h's LengthSq that is always inlined.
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
// Described above TakeDownLengthSq.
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
    if (RawAt<float>(p, 0x5F0) != -1.0f && !(RawAt<float>(p, 0xC) > RawAt<float>(p, 0x5F0) + g_maxCrashWaitTime)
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

// ---- The data of the takedown award (CAwardTracker::Credit 0x1994D0, combo.cpp) ----
#include "camera/tracktables.h"         // FindTrackIndex 0x158640, GetTrackRegion 0x1586A0
#include "traffic/trafficcar.h"         // g_trafficDrivers 0x625FB0
#include "world/trafficnet.h"           // g_trafficWorld 0x6137E0
#include "world/worldstream.h"          // CWorldStream::SectionOfB 0x19CEE0

extern int   g_takedownPoints;          // 0x003F746C (1000) a takedown
extern int   g_revengePoints;           // 0x003F7470 (350) the revenge bonus
extern int   g_psycheOutPoints;        // 0x003F7474 (150) a Psyche Out (message 0xA9)
extern int   g_aftertouchTakedownPoints;      // 0x003F7478 (250) an aftertouch takedown (flagB; message from g_slamMessages)
extern float g_takedownChainWindowA;    // 0x003F7410 (1.0) s between takedowns for the quick chain
extern float g_takedownChainWindowB;    // 0x003F7414 (30.0) s for the long chain
extern int   g_takedownChainPoints[10];  // 0x003F7508 quick chain [0..], long chain [3..] (the game indexes up to 4)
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


// ==== data this file owns ====
float g_boundsStartMin[3] = { 10000.0f, 10000.0f, 10000.0f }; // 0x003F7388 (nothing reads the two)
float g_boundsStartMax[3] = { -10000.0f, -10000.0f, -10000.0f }; // 0x003F7394
float g_airMinDistance = 5.0f;                              // 0x003F73A0
float g_airBoostRate = 2.0f;                              // 0x003F73A4
float g_oncomingMinSpeed = 30.0f;                        // 0x003F73A8
float g_oncomingMinDistance = 10.0f;                         // 0x003F73AC
float g_oncomingBoostRate = 0.3f;                        // 0x003F73B0
float g_driftMinSpeed = 30.0f;                           // 0x003F73B4
float g_driftMinDistance = 10.0f;                            // 0x003F73B8
float g_driftBoostRate = 1.0f;                           // 0x003F73BC
float g_nearTrafficMargin = 2.0f;                        // 0x003F73C0
float g_nearMissMinSpeed = 30.0f;                             // 0x003F73C4
float g_nearMissChainMinSpeed = 30.0f;                             // 0x003F73C8
float g_nearMissBoost = 60.0f;                             // 0x003F73CC
float g_nearMissChainTime = 5.0f;                            // 0x003F73D0
float g_crashEscapeRadius = 8.0f;                              // 0x003F73D4
float g_crashEscapeInterval = 1.0f;                              // 0x003F73D8
float g_crashEscapeClearTime = 3.0f;                              // 0x003F73DC
float g_crashEscapeMinSpeed = 70.0f;                             // 0x003F73E0
float g_crashEscapeBoost = 120.0f;                            // 0x003F73E4
float g_crashBoostLossRatio = 0.5f;                              // 0x003F73E8
float g_slamBoost = 360.0f;                       // 0x003F73EC
float g_rubbingMinTime = 0.3f;                              // 0x003F73F0
float g_rubbingBoost = 15.0f;                             // 0x003F73F4
float g_boostStartBoost = 50.0f;                              // 0x003F73F8
float g_takedownBoost = 720.0f;                          // 0x003F73FC
float g_carClearWaitTime = 1.0f;                           // 0x003F7400
float g_maxCrashWaitTime = 1.0f;                              // 0x003F7404
float g_maxCrashWaitTimeNoSlam = 0.5f;                              // 0x003F7408
float g_takedownContactMin = 0.5f;                       // 0x003F740C
float g_takedownChainWindowA = 1.0f;                     // 0x003F7410
float g_takedownChainWindowB = 30.0f;                    // 0x003F7414
float g_doubleRevengeWindow = 60.0f;                             // 0x003F7418
float g_propHitChainTime = 2.0f;                              // 0x003F741C
float g_propHitBoost = 3.0f;                            // 0x003F7420
float g_lapAwardBoostA = 120.0f;                         // 0x003F7424
float g_lapAwardBoostB = 240.0f;                         // 0x003F7428
float g_tradeBoost = 3.0f;                               // 0x003F742C
int g_propHitPoints = 10;                             // 0x003F7430
int g_rubbingPoints = 5;                                   // 0x003F7434
int g_tradePoints = 25;                                  // 0x003F7438
int g_boostStartPoints = 50;                                  // 0x003F743C
int g_crashEscapePoints = 100;                                 // 0x003F7440
int g_tradePointsBonus = 15;                             // 0x003F7444
int g_slamPoints[4] = { 20, 20, 20, 20 };                // 0x003F7448
int g_superSlamPoints[4] = { 30, 30, 30, 30 };            // 0x003F7458
int g_lapAwardPointsA = 500;                             // 0x003F7468
int g_takedownPoints = 1000;                             // 0x003F746C
int g_revengePoints = 350;                               // 0x003F7470
int g_psycheOutPoints = 150;                            // 0x003F7474
int g_aftertouchTakedownPoints = 250;                          // 0x003F7478
int g_lapAwardPointsB = 1000;                            // 0x003F747C
int g_nearMissPoints = 20;                                  // 0x003F7480
int g_lapLeadPoints = 250;                               // 0x003F7484
int g_youWereLuckyPoints = 15;                                  // 0x003F7488
int g_takedownDeniedPoints = 10;                                  // 0x003F748C
int g_airAwards[4] = { 100, 250, 500, 1000 };          // 0x003F7490
int g_oncomingAwards[4] = { 100, 250, 500, 1000 };       // 0x003F74A0
int g_driftAwards[4] = { 100, 250, 500, 1000 };          // 0x003F74B0
int g_tailgatePoints[3] = { 5, 10, 15 };                 // 0x003F74C0
int g_rubbingAwards[3] = { 5, 10, 15 };                    // 0x003F74CC
int g_grindPoints[3] = { 5, 10, 15 };                    // 0x003F74D8
int g_nearMissAwards[4] = { 5, 10, 15, 25 };                // 0x003F74E4
int g_positionPoints[5] = { 500, 400, 300, 200, 100 };   // 0x003F74F4 (entry 0 is position 1)
int g_takedownChainPoints[10] = { 300, 500, 750, 1000, 300, 500, 750, 1000, 300, 500 }; // 0x003F7508 (double takedown 4, takedown spree 4, double revenge 2)
int g_roadRageTakedownPoints[8] = { 100, 250, 500, 1000, 1250, 1500, 1750, 2000 }; // 0x003F7530
float g_airMinima[4] = { 15.0f, 30.0f, 60.0f, 90.0f }; // 0x003F7550
float g_oncomingMinima[4] = { 50.0f, 100.0f, 200.0f, 300.0f }; // 0x003F7560
float g_driftMinima[4] = { 45.0f, 90.0f, 180.0f, 270.0f }; // 0x003F7570
float g_tailgateMinima[3] = { 1.0f, 5.0f, 10.0f };    // 0x003F7580
float g_rubbingMinima[3] = { 0.1f, 4.0f, 8.0f };     // 0x003F758C
float g_grindMinima[3] = { 0.1f, 4.0f, 8.0f };     // 0x003F7598
float g_nearMissMinima[4] = { 999.0f, 2.0f, 5.0f, 9.0f }; // 0x003F75A4
float g_tailgateMaxDistance = 15.0f;                             // 0x003F75B4
float g_psycheOutMinDistance = 7.0f;                              // 0x003F75B8
float g_tailgateConeAngle = 15.0f;                             // 0x003F75BC
float g_tailgateBoostRate = 15.0f;                             // 0x003F75C0
float g_tailgateMinTime = 0.5f;                              // 0x003F75C4
float g_grindMinTime = 3.0f;                              // 0x003F75C8
float g_grindBoostRate = 15.0f;                          // 0x003F75CC
float g_distanceMedals = 4.0f;                              // 0x003F75D0
float g_score3F75D4 = 7.0f;                              // 0x003F75D4 (this and the next: entries 1 and 2 of the three registered at 0x3F75D0)
float g_score3F75D8 = 12.0f;                             // 0x003F75D8
int g_comboRepeatPoints[10] = { 0, 0, 0, 0, 20, 30, 20, 30, 20, 50 }; // 0x003F75DC (two per kind, kinds 0 and 1 are empty)
int g_comboRepeatPointsSlam[10] = { 0, 0, 0, 0, 40, 50, 30, 40, 50, 75 }; // 0x003F7604
int g_score4A1E2C = 0;                                   // 0x004A1E2C
// ==== end of data ====
