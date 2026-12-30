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
#include "core/rdataconst.h"
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/snapshotbuffer.h"
#include "game/memoryblock.h"
#include "app/racetask.h"
#include "world/eventmarkers.h"         // CEventHeader
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"
#include "gamemodes/memorymanagerxbox.h"
#include "traffic/trafficcar.h"
#include "frontend/frontendrequest.h"   // CRASHFACTOR_

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krScoreZero             = 0.0f;
extern const char kScoreCfg[64] = "../Export/ValueDB/Score.cfg";    // 0x003A4990
const float krScoreOneA             = 1.0f;
const float krScoreOneB             = 1.0f;
const float krScoreOneC             = 1.0f;
const float krScoreSecondsPerMinute = 60.0f;
const float krScoreSlowestSpeed     = 40.0f;                            // mph
extern const int g_seriesPointTab[6] = { 6, 4, 3, 2, 1, 0 };   // 0x003A49E4
const float krScoreValue160         = 160.0f;                           // metres: a takedown further away than this does not count
extern const int kFastBoostPoints[3] = { 20, 50, 150 };   // 0x003A4A00
#pragma comment(linker, "/alternatename:?g_fastBoostPoints@@3PAHA=?kFastBoostPoints@@3QBHB")
extern const float kScoreEventLevels[4] = { 8.0f, 15.0f, 30.0f, 120.0f };   // 0x003A4A0C
#pragma comment(linker, "/alternatename:?g_fastBoostMinima@@3PAMA=?kScoreEventLevels@@3QBMB")

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants495(float r) { return r * krScoreThree + r * krScoreValue04 + r * krScoreZero + r * krScoreOneA + r * krScoreOneB + r * krScoreOneC + r * krScoreSecondsPerMinute + r * krScoreSlowestSpeed; }

// ONLY-MATCHING: tells the compiler that other code may change g_slotCars. The linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeSlotCars[] = { g_slotCars };
#include "core/conv.h"
#include "core/valuedb.h"
#include "score/combo.h"
#include "ai/aibehaviour.h"

extern CScoreCombo *ScoreComboReset(CScoreCombo *combo);   // 0x1991F0 (returns `combo`)
extern int g_tailgatePoints[];                              // 0x3F74C0

// Contacts between a racer of this console and one of another, for the other consoles: they go out with the car messages
// (net/networkplayer.cpp). The next six and NetFlagSet_A / _B below set one bit in every connected player's record: 1 a takedown,
// 2 a slam, 4 a shunt, 8 trading paint, 0x10 grinding. _A (m_eventFlagsA): the racer in `slot`, of another console, did it to
// ours; _B (m_eventFlagsB): ours did it to the racer in `slot`. They must reach the byte through these two functions.
static inline unsigned char &EventFlagsA(CNetPlayer *player, int slot) { return player->m_eventFlagsA[slot]; }
static inline unsigned char &EventFlagsB(CNetPlayer *player, int slot) { return player->m_eventFlagsB[slot]; }

// FUNCTION: 0x00190270
void NetFlag10_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsA(session->m_players[i], slot) |= 0x10;
}

// FUNCTION: 0x001902a0
void NetFlag10_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsB(session->m_players[i], slot) |= 0x10;
}

// FUNCTION: 0x001902d0
void NetFlag08_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsA(session->m_players[i], slot) |= 0x08;
}

// FUNCTION: 0x00190300
void NetFlag08_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsB(session->m_players[i], slot) |= 0x08;
}

// FUNCTION: 0x001903d0
void NetFlag01_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsA(session->m_players[i], slot) |= 0x01;
}

// FUNCTION: 0x00190400
void NetFlag01_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            EventFlagsB(session->m_players[i], slot) |= 0x01;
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
extern float g_takedownContactMin, g_doubleTakedownWindow, g_takedownSpreeWindow, g_doubleRevengeWindow, g_propHitChainTime;
extern float g_propHitBoost, g_perfectLapBoost, g_burnoutLapBoost, g_crashBoostLossRatio;
extern int   g_propHitPoints, g_rubbingPoints, g_tradePoints, g_boostStartPoints, g_crashEscapePoints, g_boostingHitPoints;
extern int   g_perfectLapPoints, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
extern int   g_noMercyPoints, g_youWereLuckyPoints, g_takedownDeniedPoints, g_burnoutLapPoints, g_nearMissPoints, g_lapLeadPoints;
extern int   g_slamPoints[4], g_superSlamPoints[4], g_airAwards[], g_oncomingAwards[], g_driftAwards[];
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[], g_takedownChainPoints[10];
extern int   g_roadRageTakedownPoints[];
extern float g_airMinima[], g_oncomingMinima[], g_driftMinima[], g_tailgateMinima[];
extern float g_rubbingMinima[], g_grindMinima[], g_nearMissMinima[];
extern float g_tailgateMaxDistance, g_psycheOutMinDistance, g_tailgateConeAngle, g_tailgateBoostRate, g_tailgateMinTime, g_grindMinTime;
extern float g_grindBoostRate, g_distanceMedals;

// FUNCTION: 0x00190430
// Registers the score tuning values (0x3F73A0..0x3F75D0) with the ValueDB while the game loads (CB3Game::LoadStep). The
// strings tell what each value is.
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
    RegisterScoreFloat(&g_doubleTakedownWindow, "Time window for getting a double takedown(Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_takedownSpreeWindow, "Time window for getting a takedown spree (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_doubleRevengeWindow, "Time window for getting a double revenge takedown (Seconds)", "Score/Boost/Takedowns", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_propHitChainTime, "Prop Hit Chain time (Seconds)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_propHitBoost, "Prop Hit Boost value (Boost units)", "Score/Boost/Props", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_perfectLapBoost, "Perfect Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_burnoutLapBoost, "Burnout Lap Boost value (Boost units)", "Score/Boost/Lap", 0.0f, 0.0f, 0, 0);
    RegisterScoreFloat(&g_crashBoostLossRatio, "Ratio of Boost Lost After Crash", "Score/Boost/Crashing", 0.0f, 1.0f, 0, 2);

    RegisterScoreInt(&g_propHitPoints, "Prop Hit BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_rubbingPoints, "Rubbing BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_tradePoints, "Tradin' Paint BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_boostStartPoints, "Boost Start BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_crashEscapePoints, "Crash Escape BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_boostingHitPoints, "Burning Slam Extra BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_perfectLapPoints, "Perfect Lap BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownPoints, "Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_revengePoints, "Revenge Takedown Bonus BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_psycheOutPoints, "Psyche Out BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_aftertouchTakedownPoints, "Aftertouch Takedown BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_noMercyPoints, "No Mercy BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_youWereLuckyPoints, "Denied (You Were Lucky) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_takedownDeniedPoints, "Denied (Takedown Denied) BP", "Score/Burnout Points", 0);
    RegisterScoreInt(&g_burnoutLapPoints, "Burnout Lap BP", "Score/Burnout Points", 0);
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
    RegisterScoreInt(&g_takedownChainPoints[4], "Takedown Spree BP", "Score/Burnout Points", 4);
    RegisterScoreInt(&g_takedownChainPoints[8],"Double Revenge BP", "Score/Burnout Points", 2);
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
// True if one of the two racers still has a revenge due on the other.
bool CRaceProgress::CheckIfNeedRevenge(CRaceProgress *other)
{
    signed char otherSlot = other->racer->progress.slot;
    if (revengeDue[otherSlot] == 0) {
        signed char mySlot = racer->progress.slot;
        if (other->revengeDue[mySlot] == 0)
            return false;
    }
    return true;
}

// FUNCTION: 0x00197720
// This racer grinds against `other`: remembers it, and for `other` who hit it last and when. Called when another console reports it;
// ConfirmGrinding does the same here.
void CRaceProgress::LinkRacer(CRacer *other)
{
    CRacer *me = racer;
    me->progress.isGrinding = true;
    me->progress.grindRacer = other;
    other->progress.contactRacer = me;
    other->progress.contactTime = other->progress.time;
}

// FUNCTION: 0x00198190
// True while the race time is within `margin` of the last slam this racer took (a negative time = none).
bool CRaceProgress::TookSlamWithin(float margin)
{
    if (0.0f > racer->progress.slamsTaken.when) {
        return false;
    }
    if (racer->progress.time > margin + racer->progress.slamsTaken.when) {
        return false;
    }
    return true;
}

// FUNCTION: 0x001981d0
// The same for the last trading of paint.
bool CRaceProgress::TradedPaintWithin(float margin)
{
    if (!((racer->progress.tradePaintTime < 0.0f || racer->progress.time > racer->progress.tradePaintTime + margin) ? false : true)) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x00198210
// The same for the last reset after a crash.
bool CRaceProgress::ResetWithin(float margin)
{
    if (!((racer->progress.resetTime < 0.0f || racer->progress.time > racer->progress.resetTime + margin) ? false : true)) {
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
// Makes the buffer ready for a recording or for the replay of one that has arrived, if its header is filled in: the first
// time it takes the memory for the packets.
bool CSnapshotBuffer::Prepare()
{
    if (hdr.state != SNAPSTATE_FILLED)
        return false;
    packetsWritten = hdr.packetsWritten;
    if (data == 0) {
        unsigned p = g_memoryManager.m_snapshotBuffer.TryAcquire(g_memoryManager.mode);
        data = (void *)p;
        int limit = g_memoryManager.m_snapshotBuffer.size;
        m_error = 0;
        base = p;
        m_size = limit;
        m_align = 0;
        cur = p;
        highWater = p;
    }
    return true;
}

// FUNCTION: 0x00190330
// The same for a slam (bit 2) or a shunt (4).
void __stdcall NetFlagSet_A(CNetSession *session, int slot, bool shunt)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (shunt)
                EventFlagsA(session->m_players[i], slot) |= 4;
            else
                EventFlagsA(session->m_players[i], slot) |= 2;
        }
}

// FUNCTION: 0x00190380
// The same for one that ours gave.
void __stdcall NetFlagSet_B(CNetSession *session, int slot, bool shunt)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (shunt)
                EventFlagsB(session->m_players[i], slot) |= 4;
            else
                EventFlagsB(session->m_players[i], slot) |= 2;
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
extern float g_doubleTakedownWindow, g_takedownSpreeWindow;    // 0x3F7410, 0x3F7414
extern float g_doubleRevengeWindow, g_propHitChainTime;                  // 0x3F7418, 0x3F741C (60.0, 2.0)
extern float g_propHitBoost, g_perfectLapBoost, g_burnoutLapBoost;   // 0x3F7420, 0x3F7424, 0x3F7428
extern float g_crashBoostLossRatio;                                 // 0x3F73E8 (0.5)
extern int   g_propHitPoints, g_rubbingPoints;             // 0x3F7430, 0x3F7434
extern int   g_tradePoints, g_boostStartPoints, g_crashEscapePoints, g_boostingHitPoints;   // 0x3F7438, 0x3F743C, 0x3F7440, 0x3F7444
extern int   g_perfectLapPoints, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
                                                            // 0x3F7468, 0x3F746C, 0x3F7470, 0x3F7474, 0x3F7478
extern int   g_noMercyPoints;                                 // 0x4A1E2C
extern int   g_youWereLuckyPoints, g_takedownDeniedPoints, g_burnoutLapPoints, g_nearMissPoints, g_lapLeadPoints;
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
    UnregisterValue(&g_doubleTakedownWindow);
    UnregisterValue(&g_takedownSpreeWindow);
    UnregisterValue(&g_doubleRevengeWindow);
    UnregisterValue(&g_propHitChainTime);
    UnregisterValue(&g_propHitBoost);
    UnregisterValue(&g_perfectLapBoost);
    UnregisterValue(&g_burnoutLapBoost);
    UnregisterValue(&g_crashBoostLossRatio);
    UnregisterValue(&g_propHitPoints);
    UnregisterValue(&g_rubbingPoints);
    UnregisterValue(&g_tradePoints);
    UnregisterValue(&g_boostStartPoints);
    UnregisterValue(&g_crashEscapePoints);
    UnregisterValue(&g_boostingHitPoints);
    UnregisterValue(&g_perfectLapPoints);
    UnregisterValue(&g_takedownPoints);
    UnregisterValue(&g_revengePoints);
    UnregisterValue(&g_psycheOutPoints);
    UnregisterValue(&g_aftertouchTakedownPoints);
    UnregisterValue(&g_noMercyPoints);
    UnregisterValue(&g_youWereLuckyPoints);
    UnregisterValue(&g_takedownDeniedPoints);
    UnregisterValue(&g_burnoutLapPoints);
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
    UnregisterValue(&g_takedownChainPoints[4]);
    UnregisterValue(&g_takedownChainPoints[8]);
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
// Records a new value and, if it reached a higher threshold than the current level, moves up. The level never falls here: the
// tracker is closed when the thing it measures is over.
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

// The two racers' cars touch in this frame: DetectNonSlamTakedowns times the contact.
// FUNCTION: 0x001979e0
void ScoreMarkTouching(CRaceProgress *progress, CRacer *other)
{
    if (progress->state != RACESTATE_FINISHED && !progress->racer->progress.crashing) {
        progress->touching[other->progress.slot] = true;
        progress->touchTimes[other->progress.slot] = progress->time;
    }
}

// FUNCTION: 0x00197680 RegisterNetworkSlam
// A slam that another console reports (DealWithShuntsAndSlams, net/networkplayer.cpp): `other` is the attacker's score, `racer` the
// victim. Their cars go to SlamImpl.
void __stdcall RegisterNetworkSlam(bool shunt, CRacer *racer, CRaceProgress *other, float strength)
{
    CONV_STACK(strength);
    SlamImpl(g_slotCars[other->racer->progress.slot].car, g_slotCars[racer->progress.slot].car,
             strength, shunt);
}

// FUNCTION: 0x001976d0 RegisterNetworkTradingPaint
// The same for trading paint.
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, float strength)
{
    CONV_STACK(strength);
    TradingPaintImpl(g_slotCars[other->racer->progress.slot].car, g_slotCars[racer->progress.slot].car, MeetArg(strength), MeetFlag(flag));
}

// FUNCTION: 0x00194550
// The gate that ends the lap: if the racer went through it in this frame, notes the time and ends the lap.
void CheckLapGate(CRaceProgress *s)
{
    if (s->lapGate && CrossedGate(s->lapGate, &s->Movement())) {
        if (s->lap >= 0)
            s->gateTimes[((s->numGates + 1) * s->lap + s->numGatesPassed) % 8] = *(int *)&s->time;
        ScoreLapEvent(s);
    }
}

// FUNCTION: 0x001945a0
// The next gate of the lap: if the racer went through it in this frame, notes the time and goes on to the one after it.
void CheckNextGate(CRaceProgress *s)
{
    if (s->gates) {
        int c = s->numGatesPassed;
        if (CrossedGate(&s->gates[c], &s->Movement())) {
            if (s->lap >= 0)
                s->gateTimes[((s->numGates + 1) * s->lap + c) % 8] = *(int *)&s->time;
            s->numGatesPassed++;
        }
    }
}

void __stdcall UpdateTakeDownStats(CRaceProgress *progress, CRaceResult *record);   // 0x197430 (below)
void FxBeginResult(const CRaceResult *result, SFxObj *fx);                          // 0x17ABB0 (crashrecorder.cpp)

// FUNCTION: 0x00197750
// The racer's car starts to crash: remembers what caused it, notes a takedown for the rivals who had a part in it (paid later, by
// CalculateScoreForTakedowns) and counts the crash. The boost ends, the lap is neither perfect nor a burnout lap any more, and an
// award that is not shown yet is dropped.
void __stdcall HandleCrashStart(const CRaceResult *result, CRaceProgress *progress)
{
    if (progress->boostBar.m_boosting && !progress->boostBar.m_locked)
        progress->boostBar.m_boostRelease = true;
    if (progress->state == RACESTATE_FINISHED)
        return;
    CAwardTracker *hit = &progress->lastHit;
    if (result == 0) {
        hit->m_hitWall = false;
        progress->lastHit.m_byTraffic = false;
        progress->lastHit.m_wallSurface = 0;
        progress->lastHit.m_hitter = 0;
        progress->lastHit.m_racer = 0;
    } else {
        *hit = *(const CAwardTracker *)result;
    }
    UpdateTakeDownStats(progress, (CRaceResult *)hit);
    int lapCrashes = progress->lapCrashes;
    int total = progress->crashes;
    SFxObj *recorder = progress->crashRecorder;
    progress->lapCrashes = lapCrashes + 1;
    progress->crashes = total + 1;
    progress->crashTime = progress->time;
    progress->burnoutLap = false;
    progress->perfectLap = false;
    if (recorder)
        FxBeginResult(result, recorder);
    progress->combo.m_award = 0;
    progress->combo.m_awardValue = 0;
    progress->combo.m_awardTime = 0.0f;
    progress->combo.m_showAward = false;
    progress->combo.m_forced = false;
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
    return RaceLength(lapIndex + 1) + (splitFrac * seg + start);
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
    return (float)cs * kHundredth + ((float)(int)(t * (1.0f / 60.0f)) * 60.0f + (float)secs);
}


// FUNCTION: 0x00199020
// Resets the award state for a racer; no award waits.
void ScoreComboAttach(CScoreCombo *combo, CRacer *racer)
{
    combo->m_racer = racer;
    combo->m_award = 0;
    combo->m_awardValue = 0;
    combo->m_awardTime = 0.0f;
    combo->m_awardLevel = 0;
    combo->m_showAward = false;
    combo->m_forced = false;
    combo->m_unusedAward = AWARD_RACEBREAKER_AVAILABLE;
    combo->m_variant = 0;
    CScoreCombo *c = ScoreComboReset(combo);
    c->m_nextAward = AWARD_NEXT_NONE;
    c->m_nextAwardTimer = -1.0f;
}

// FUNCTION: 0x001992f0
// True for the everyday awards, which a quarter of a second after they were posted no longer keep a lower one off the screen
// (ScoreComboUpdate). False for takedowns, places, laps, medals and eliminations.
bool ScoreAwardIsPlain(int msg)
{
    if (msg == AWARD_BRONZE_MEDAL || msg == AWARD_SILVER_MEDAL || msg == AWARD_GOLD_MEDAL)
        return false;
    if (msg >= AWARD_TAKEDOWN && msg <= AWARD_RACEBREAKER_AVAILABLE)
        return false;
    if (msg == AWARD_TARGET_ELIMINATED || msg == AWARD_ELIMINATED || msg == AWARD_TOOK_1ST || msg == AWARD_TOOK_2ND
        || msg == AWARD_TOOK_3RD || msg == AWARD_TOOK_4TH || msg == AWARD_TOOK_5TH || msg == AWARD_LAP_LEADER || msg == AWARD_PERFECT_LAP || msg == AWARD_BURNING_LAP)
        return false;
    return true;
}
void ScoreTailgateAward(CScoreCombo *combo, void *tracker);

extern float g_maxCrashWaitTime;             // 0x003F7404 (1.0)
extern float g_propHitBoost;           // 0x003F7420 (3.0)
extern int   g_propHitPoints;        // 0x003F7430 (10)
extern int   g_youWereLuckyPoints;             // 0x003F7488 (15)
extern int   g_takedownDeniedPoints;             // 0x003F748C (10)
void __fastcall HandleNonFatalCollision(CRaceProgress *progress, int arg);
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
        else if (x->racer->progress.slot > y->racer->progress.slot)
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
// The racer hit a prop: counts it, adds boost and, when the mode scores, points times the chain. The time must be
// copied as an int, and the chain computed into a local before the stores.
void HandlePropHit(CRaceProgress *p)
{
    if (p->state != RACESTATE_FINISHED) {
        if (RacerNoAwards(p->racer))
            return;
        int chain = p->propChain + 1;
        *(int *)&p->propHitTime = *(int *)&p->time;
        p->propHits = p->propHits + 1;
        p->propChain = chain;
        if (p->propChain > p->bestPropChain)
            p->bestPropChain = p->propChain;
        p->boostBar.Add(g_propHitBoost);
        int n = p->propChain * g_propHitPoints;
        if (g_game.current->mode->GetScoreModeFlags() & 1) {
            int pts = (int)(float)n;
            ProgressTotalPoints(p) += pts;
            p->drivingPoints += pts;
        }
    }
}
void PostTakedownDenied(CScoreCombo *combo);
void PostLuckyEscape(CScoreCombo *combo);

// FUNCTION: 0x00197920 ?HandleNonFatalCollision@@YIXPAUCRaceProgress@@H@Z
// The racer touched a traffic car (`arg`, a CB3TrafficVehicle) without a crash. If the racer and a rival have hit each other within
// the last second (contactRacer: whichever of the two gave the hit), that is a takedown denied (ScoreWindowAwards). The traffic car
// no longer counts for a near miss.
// The window test must stay `!(time > field + g)` with the field read twice.
void __fastcall HandleNonFatalCollision(CRaceProgress *p, int arg)
{
    if (p->state == RACESTATE_FINISHED)
        return;
    if (RacerNoAwards(p->racer))
        return;
    if (p->contactTime != -1.0f) {
        if (!(p->time > p->contactTime + g_maxCrashWaitTime) && p->contactRacer != 0) {
            p->takedownDenied = true;
            p->youWereLucky = true;
            p->nonFatalHitTime = p->time;
        }
    }
    int leader = (int)((CB3TrafficVehicle *)arg)->m_leader;     // a trailer counts as the car that tows it
    if (leader)
        arg = leader;
    unsigned char id = ((CB3TrafficVehicle *)arg)->m_index;
    int i;
    for (i = 0; i < 8; i++) {
        if (p->nearCars[i] == id) {
            p->nearCarArmed[i] = false;
            return;
        }
    }
    for (i = 0; i < 8; i++) {
        if (p->nearCars[i] == 0xFF) {
            p->nearCars[i] = id;
            p->nearCarTimes[i] = p->time;
            p->nearCarArmed[i] = false;
            return;
        }
    }
}

// FUNCTION: 0x00194490
// Starts the first lap: remembers the current distance as the lap start (once the gate, if any, has been crossed). The later
// laps begin in ScoreLapEvent, which leaves lapStart alone.
void ProgressStartLap(CRaceProgress *p)
{
    if (p->startGate && !CrossedGate(p->startGate, &p->Movement()))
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
            pos = RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
    }
    p->lapStartTime = p->time;
    bool boosting = p->boostBar.m_boosting;
    p->lapStart = pos;
    p->lap = 0;
    p->perfectLap = true;
    if (boosting)
        p->burnoutLap = true;
}

#include "vehicle/raceposition.h"
#include "vehicle/carentity.h"
#include "fx/fxtypes.h"
#include <float.h>

// The rules of the session's game mode. A macro for the code below that is compiled with inline_depth(0), and a function,
// which some places need to match.
#define SESSION_MODE() (g_session->mode)
static inline CB3StageLogic *&SessionMode() { return SESSION_MODE(); }

extern int g_positionPoints[];                  // 0x003F74F4
void FillCrashScore(CRaceProgress *p);      // 0x198390
#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C

// FUNCTION: 0x00197180
// Awards the points for each place that is better than the best one so far (awardedRank), so each place pays once in a race. Only
// with computer drivers or a second player here.
void __stdcall ScorePositionAwards(CRaceProgress *p)
{
    while (p->awardedRank > p->rank) {
        int n = --p->awardedRank;
        if (g_raceState.numAIDrivers > 0 || g_raceState.numLocal > 1) {
            int value = g_positionPoints[n - 1];
            if (SESSION_MODE()->GetScoreModeFlags() & 1) {
                int pts = (int)(float)value;
                ProgressTotalPoints(p) += pts;
                p->drivingPoints += pts;
            }
            if (SESSION_MODE()->GetScoreModeFlags() & 1) {
                int msg;
                if (p->awardedRank == 5)
                    msg = AWARD_TOOK_5TH;
                else if (p->awardedRank == 4)
                    msg = AWARD_TOOK_4TH;
                else if (p->awardedRank == 3)
                    msg = AWARD_TOOK_3RD;
                else
                    msg = 0x7D + (p->awardedRank != 2);     // AWARD_TOOK_2ND or _1ST. ONLY-MATCHING: the number
                p->combo.Post(msg, value, 1, false);
            }
            p->rankAwardTime = p->time;
        }
    }
}

// FUNCTION: 0x00197840 HandleCrashReset
// The racer's car is back on the road after a crash: forgets hits, slams and pending awards.
void HandleCrashReset(CRaceProgress *p)
{
    SFxObj *recorder = p->crashRecorder;
    if (recorder)
        recorder->m_endRequested = true;
    if (p->state == RACESTATE_FINISHED)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        p->takedownTimes[i] = -1.0f;
        p->takedownAftertouch[i] = false;
        p->takedownPsycheOut[i] = false;
    }
    p->resetTime = p->time;
    p->takenDown = false;
    p->burnoutLap = false;
    p->perfectLap = false;
    p->revengeTaken = false;
    p->tradePaintTime = -1.0f;
    p->slamsTaken.when = -1.0f;
    p->slamTime = -1.0f;
    p->isGrinding = false;
    p->takedownDenied = false;
    p->youWereLucky = false;
    p->m504 = false;
    p->m505 = false;
    p->takedownCredit = 0;
    ScoreComboReset(&p->combo);
    p->contactRacer = 0;
    p->contactTime = -1.0f;
}

// FUNCTION: 0x00195ce0
// Pays out the two "Denied" awards ("You Were Lucky" g_youWereLuckyPoints, "Takedown Denied" g_takedownDeniedPoints) while the crash
// wait time (g_maxCrashWaitTime) since the hit between the two racers is still running. The rival gets the message TAKEDOWN DENIED,
// but the points of both go to this racer, who escaped.
void ScoreWindowAwards(CRaceProgress *p)
{
    if (!p->takedownDenied)
        return;
    if (p->contactTime == -1.0f)
        return;
    float lim = g_maxCrashWaitTime + p->contactTime;
    if (p->time > lim)
        return;
    CRacer *rival = p->contactRacer;
    if (!rival)
        return;
    if (p->youWereLucky) {
        PostLuckyEscape(&p->combo);
        int value = g_youWereLuckyPoints;
        if (SESSION_MODE()->GetScoreModeFlags() & 1) {
            int pts = (int)(float)value;
            ProgressTotalPoints(p) += pts;
            p->attackPoints += pts;
        }
    }
    PostTakedownDenied(&rival->progress.combo);
    int value = g_takedownDeniedPoints;
    if (SESSION_MODE()->GetScoreModeFlags() & 1) {
        int pts = (int)(float)value;
        ProgressTotalPoints(p) += pts;
        p->attackPoints += pts;
    }
    p->takedownDenied = false;
    p->youWereLucky = false;
}

// FUNCTION: 0x00194200 ?IsAheadOf@CRaceProgress@@QBE_NPBU1@@Z
// Whether this racer is ahead of `b`: finished racers first (by the order they finished in), then the active ones,
// then lap, split and the place within the split, at last the slot number.
bool CRaceProgress::IsAheadOf(const CRaceProgress *b) const
{
    const CRaceProgress *a = this;
    if (a->state == RACESTATE_FINISHED && a->finishReason == FINISH_FINISHED) {
        if (b->state == RACESTATE_FINISHED && b->finishReason == FINISH_FINISHED)
        {
            if (a->racer->progress.finalScore.rank < b->racer->progress.finalScore.rank)
                return true;
            return false;
        }
        return true;
    }
    if (b->state == RACESTATE_FINISHED && b->finishReason == FINISH_FINISHED)
        return false;
    CRacer *rb = b->racer;
    CRacer *ra = a->racer;
    bool fa = ra->progress.active;
    if (fa != rb->progress.active)
        return fa;
    if (a->lapIndex > b->lapIndex)
        return true;
    if (a->lapIndex < b->lapIndex)
        return false;
    if (a->split > b->split)
        return true;
    if (a->split < b->split)
        return false;
    if (a->splitFrac > b->splitFrac)
        return true;
    if (b->splitFrac > a->splitFrac)
        return false;
    if (ra->progress.slot > rb->progress.slot)
        return true;
    return false;
}

// The car of a racer slot, and the racer of such a car.
#define SLOT_CAR(slot) ((CCarEntity *)g_slotCars[slot].car)
#define SLOT_RACER(car) (((CCarEntity *)(car))->m_racer)

// FUNCTION: 0x00197ea0 ConfirmGrinding
// Racer a grinds against racer b, when both go at least 40 mph.
bool ConfirmGrinding(CRacer *a, CRacer *b)
{
    if (a->progress.state == RACESTATE_FINISHED || b->progress.state == RACESTATE_FINISHED)
        return false;
    if (SLOT_CAR(a->progress.slot)->m_speed * kMpsToMph < 40.0f)      // mph; must be a literal
        return false;
    if (SLOT_CAR(b->progress.slot)->m_speed * kMpsToMph < 40.0f)
        return false;
    a->progress.isGrinding = true;
    a->progress.grindRacer = b;
    int t = *(int *)&b->progress.time;
    b->progress.contactRacer = a;
    *(int *)&b->progress.contactTime = t;
    if (a->progress.kind == RACERKIND_NETWORK && b->progress.kind == RACERKIND_PLAYER)
        NetFlag10_A(&g_netSession, a->progress.slot);
    else if (a->progress.kind == RACERKIND_PLAYER && b->progress.kind == RACERKIND_NETWORK)
        NetFlag10_B(&g_netSession, b->progress.slot);
    return true;
}

// FUNCTION: 0x001986a0 ?SetFinished@CRaceProgress@@QAEXH@Z
// Ends the racer's race for `reason` (FINISH_; out or retired: the time becomes "none"). In a crash event
// it also chooses the medal for the total.
void CRaceProgress::SetFinished(int reason)
{
    finishReason = reason;
    state = RACESTATE_FINISHED;
    if (g_game.IsCrashMode() && !g_snapshotReplaying)
        if (!g_snapshotReplaying) {
            FillCrashScore(this);
        }
    if (!isPursuer) {
        if (reason == FINISH_FINISHED) {
            if (racer->progress.kind == RACERKIND_PLAYER) {
                playerFinished = true;
            }
        }
    }
    if (g_game.IsCrashMode()) {
        if (!g_snapshotReplaying) {
            int v = crashTotal;
            int bronze = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_BRONZE];
            int silver = (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_SILVER];
            if (v >= (int)g_currentEvent->m_medalLimits[CEventHeader::LIMIT_GOLD]) {
                crashMedal = MEDAL_GOLD;
            } else if (v >= silver)
                crashMedal = MEDAL_SILVER;
            else
                crashMedal = (v >= bronze) ? MEDAL_BRONZE : MEDAL_NONE;
        }
    }
    if (reason == FINISH_OUT || reason == FINISH_RETIRED) {
        time = FLT_MAX;
        if (lapsCompleted == 0)
            bestLapTime = FLT_MAX;
        if (!isPursuer)
            retired = true;
    }
}

#include "world/entitymgr.h"
extern float g_boostStartBoost;                      // 0x003F73F8 (50.0)
extern int   g_boostStartPoints;                     // 0x003F743C (50)
void ScoreComboExpire(CScoreCombo *combo);      // 0x1991B0

// FUNCTION: 0x001991f0
// Clears the combo state: history table back to -1 and every timer disarmed. Returns `combo`.
CScoreCombo *ScoreComboReset(CScoreCombo *combo)
{
    SComboSlot *slot = combo->m_history;
    for (int i = 0; i < 6; i++, slot++) {
        slot->m_04 = 0;
        slot->m_00 = -1.0f;
        for (int j = 0; j < 6; j++)
            ((float *)slot->m_08)[j] = -1.0f;
    }
    combo->m_lastVictim = 0;
    combo->m_stepTime = -1.0f;
    combo->m_lastTime = -1.0f;
    combo->m_stepKind = COMBOSTEP_NONE;
    combo->m_kind = COMBOKIND_NONE;
    combo->m_count = 0;
    combo->m_slamCombo = false;
    combo->m_hitBy = 0;
    combo->m_hitByTime = -1.0f;
    combo->m_slamKind = 0;
    combo->m_slamWeakVictim = false;
    combo->m_slamBoosting = false;
    combo->m_revenge = false;
    combo->m_psycheOut = false;
    combo->m_hitWall = false;
    combo->m_hitter = 0;
    combo->m_doubleEnd = -1.0f;
    combo->m_doubleCount = 0;
    combo->m_spreeEnd = -1.0f;
    combo->m_spreeCount = 0;
    combo->m_revengeEnd = -1.0f;
    combo->m_revengeCount = 0;
    combo->m_numAftertouch = 0;
    for (int k = 0; k < 6; k++)
        combo->m_takedownTimes[k] = -1.0f;
    return combo;
}

#pragma inline_depth(0)
// FUNCTION: 0x00197ad0
// Awards a Boost Start: boost, points (when the mode scores) and the message BOOST START!
void HandleBoostStart(CRaceProgress *p)
{
    if (p->state != RACESTATE_FINISHED) {
        p->boostBar.Add(g_boostStartBoost);
        int pts = g_boostStartPoints;
        if (SESSION_MODE()->GetScoreModeFlags() & 1) {
            int n = (int)(float) pts;
            int *pb = &p->drivingPoints;
            int *pa = &p->points;
            *pa += n;
            *pb += n;
        }
        pts = g_boostStartPoints;
        if (!g_game.IsCrashMode()) {
            if (p->combo.m_award > AWARD_BOOST_START) {
                if (1 & SESSION_MODE()->GetScoreModeFlags()) {
                    p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                    return;
                } else {
                    return;
                }
            }
            p->combo.m_forced = false;
            if (p->combo.m_racer->progress.crashing)
                return;
            if (!(SESSION_MODE()->GetScoreModeFlags() & 1))
                pts = 0;
            p->combo.m_award = AWARD_BOOST_START;
            p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
            p->combo.m_awardTime = p->combo.m_racer->progress.time;
            p->combo.m_showAward = true;
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00198e60
// Registers a takedown of `victim` by `p`'s racer: counts it, moves the medal up by the event's levels, credits the award and
// settles the revenge. If the victim no longer crashes, `tracker` stays 0 and Credit runs with a null `this`, which it allows.
// Returns false if the victim was already taken down.
bool ScoreTakedown(CRacer *victim, CRaceProgress *p)
{
    CAwardTracker *tracker = 0;
    if (RacerNoAwards(victim))
        tracker = &victim->progress.lastHit;
    if (!victim->progress.takenDown) {
        victim->progress.takenDownBy = p->racer;
        victim->progress.takenDown = true;
        victim->progress.wasTakenDown = true;
        // ONLY-MATCHING: the time through a reference, the count through a volatile read, and the equal arms on `i` below.
        const int &time = *(int *)&p->time;
        int now = time;
        int hits = *(MATCH_VOLATILE int *)&p->takedowns;
        *(int *)&p->takedownTime = now;
        const int *levels = p->takedownTargets;
        p->takedowns = ++hits;
        p->lastTakedown = victim;
        if (levels) {
            int i = 3;
            const int *lp = levels + 3;
            do {
                i--;
                lp--;
                if (hits >= (i ? *lp : *lp)) {
                    int cur = p->takedownMedal;
                    if (i > cur || cur == MEDAL_NONE) {
                        p->takedownMedal = i;
                        break;
                    }
                }
            } while (i != 0);
        }
        // ONLY-MATCHING: both flags of the victim's slot through one pointer.
        unsigned char *byVictim = (unsigned char *)p + victim->progress.slot;
        tracker->Credit(&p->combo, victim, byVictim[offsetof(CRaceProgress, takedownPsycheOut)],
                        byVictim[offsetof(CRaceProgress, takedownAftertouch)]);
        SESSION_MODE()->OnTakedown(victim, p->racer);
        bool *due = &p->revengeDue[victim->progress.slot];
        if (*due) {
            *due = false;
            victim->progress.revengeTaken = true;
        } else {
            victim->progress.revengeDue[p->racer->progress.slot] = true;
        }
        if (victim->progress.kind == RACERKIND_AI)
            victim->progress.catchupAllowedTime = victim->progress.time + 5.0f;
        return true;
    }
    return false;
}

// An empty score for the racer in slot `id`: both the running one and the copy for the end of the race.
// FUNCTION: 0x00192d70 ?Prepare@CB3FinishedScore@@
bool CB3FinishedScore::Prepare(short id)
{
    CONV_STACK(id);
    rank = id;
    finishReason = FINISH_NONE;
    time = 0.0f;
    distanceDriven = 0.0f;
    lapsCompleted = 0;
    eliminationOrder = -1;
    lap = -1;
    for (int i = 0; i < 9; i++)
        lapAndBestTimes[i] = FLT_MAX;
    bestLap = -1;
    awardedRank = g_raceState.numRacers;
    rankAwardTime = -1.0f;
    points = 0;
    for (int i = 0; i < 6; i++)
        distances[i] = 0.0f;
    takedowns = 0;
    carsWrecked = 0;
    lapTimeMedal = MEDAL_NONE;
    takedownMedal = MEDAL_NONE;
    crashMedal = MEDAL_NONE;
    lapTimeTargets = 0;
    takedownTargets = 0;
    crashDamage = -1;
    carsCrashed = -1;
    crashMultiplier = 0;
    cashBonus = 0;
    crashPickups = 0;
    scoreStolen = false;
    crashTotal = 0;
    crashes = 0;
    isPursuer = false;
    retired = false;
    playerFinished = false;
    for (int i = 0; i < 7; i++)
        tallies[i] = 0;
    return true;
}

// FUNCTION: 0x00199080
// Per-frame upkeep of a combo: drops a plain award that was not shown within a quarter of a second, ends the combo 8 s after its
// last contact and the times for a double takedown, spree and revenge, and counts down to the award that waits.
void ScoreComboUpdate(CScoreCombo *c)
{
    CRacer *racer = c->m_racer;
    float t = racer->progress.time;
    if (c->m_awardTime > 0.0f && c->m_awardTime + 0.25f <= t) {
        if (ScoreAwardIsPlain(c->m_award))
            c->m_award = 0;
    }
    if (t >= c->m_hitByTime + 8.0f)
        c->m_hitBy = 0;
    if (c->m_kind != COMBOKIND_NONE && t >= c->m_stepTime + 8.0f)
        c->m_kind = COMBOKIND_NONE;
    if (c->m_doubleCount != 0 && t >= c->m_doubleEnd) {
        c->m_doubleCount = 0;
        c->m_doubleEnd = -1.0f;
    }
    if (c->m_spreeCount != 0 && t >= c->m_spreeEnd) {
        c->m_spreeCount = 0;
        c->m_spreeEnd = -1.0f;
    }
    if (c->m_revengeCount != 0 && t >= c->m_revengeEnd) {
        c->m_revengeCount = 0;
        c->m_revengeEnd = -1.0f;
    }
    float left = c->m_nextAwardTimer;
    if (left != -1.0f) {
        left -= g_frameTime;
        c->m_nextAwardTimer = left;
        if (left <= 0.0f) {
            c->m_nextAwardTimer = 0.0f;
            if (!RacerNoAwards(racer))
                ScoreComboExpire(c);
        }
    }
}

// FUNCTION: 0x001991B0
// The wait for the next award is over: post it, or, while an award above AWARD_TAKEDOWN is there, try again in the next frame.
void ScoreComboExpire(CScoreCombo *c)
{
    if (c->m_award <= AWARD_TAKEDOWN) {
        int msg = c->m_nextAward;
        c->Post(msg, 0, -1, false);
        c->m_nextAward = AWARD_NEXT_NONE;
        c->m_nextAwardTimer = -1.0f;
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
void __stdcall ScoreComboStep(CScoreCombo *combo, int kind, CRacer *victim, int value, int event);

// The other racer of `q`'s last hit, if that is less than a second old, else 0.
static __forceinline CRacer *RecentContact(CRaceProgress *q)
{
    CRacer *r;
    if (q->contactTime == -1.0f)
        r = 0;
    else if (q->time > q->contactTime + 1.0f)
        r = 0;
    else
        r = q->contactRacer;
    return r;
}

// The race time is within a second of one of the times the score remembers (a negative time = none).
static __forceinline bool MarkWithin(CRaceProgress *q, float CRaceProgress::*mark)
{
    return (q->racer->progress.*mark < 0.0f || q->racer->progress.time > q->racer->progress.*mark + 1.0f) ? false : true;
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
// Pays out the takedowns that UpdateTakeDownStats noted, one second later (g_carClearWaitTime), those by aftertouch at once. A racer
// who is crashing at that moment loses it, unless it was by aftertouch. Must stay: the plain for loop with a pointer to the
// current time, and the victim read through CWorldRaceView4D8.
void __stdcall CalculateScoreForTakedowns(CRaceProgress *p)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        float *t = &p->takedownTimes[i];
        if (*t >= 0.0f) {
            if (p->time >= *t + g_carClearWaitTime || p->takedownAftertouch[i]) {
                if (!p->racer->progress.crashing || p->takedownAftertouch[i]) {
                    CRacer *victim = ((CWorldRaceView4D8 *)&g_world)->race.racers[i];
                    if (ScoreTakedown(victim, p)) {
                        if (victim->progress.kind == RACERKIND_PLAYER && p->racer->progress.kind == RACERKIND_NETWORK)
                            NetFlag01_A(&g_netSession, p->racer->progress.slot);
                        else if (victim->progress.kind == RACERKIND_NETWORK && p->racer->progress.kind == RACERKIND_PLAYER)
                            NetFlag01_B(&g_netSession, victim->progress.slot);
                    }
                }
                *t = -1.0f;
                p->takedownPsycheOut[i] = p->takedownAftertouch[i] = false;
            }
        }
    }
    CRacer *last = p->lastTakedown;
    if (last && !RacerNoAwards(last))
        p->lastTakedown = 0;
}

// FUNCTION: 0x00197260 UpdateGrinding
// Per-frame step of grinding against another car (g_grindBoostRate and g_grindPoints are the Grinding values): feeds the
// threshold tracker and the boost bar, and pays the points out when it is over. An AI racer that is ground long enough is
// pushed away and starts to crash. The volatile read of g_frameTime must stay (ONLY-MATCHING).
void UpdateGrinding(CRaceProgress *p)
{
    if (p->isGrinding) {
        float t = g_frameTime + p->grinding.value;
        CThresholdTracker *streak = &p->grinding;
        ThresholdUpdate(streak, t);
        p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_grindBoostRate);
        p->isGrinding = false;
        p->grinding.active = true;
        CRacer *v = p->grindRacer;
        if (v && !RacerNoAwards(v) && v->progress.kind == RACERKIND_AI
            && p->grinding.level == p->grinding.count - 1
            && streak->value >= 1.0f) {
            CRacer *self = p->racer;
            CVec4 diff;
            diff.v = _mm_sub_ps(self->Position().v, v->Position().v);
            CSlotCar *car = g_slotCars[v->progress.slot].car;
            if (0.0f > diff.Dot(self->Left()))
                car->FireAirRamWithDirection(RAM_LEFT, 0.25f, &((CCarEntity *)car)->m_matrix->row[1]);
            else
                car->FireAirRamWithDirection(RAM_RIGHT, 0.25f, &((CCarEntity *)car)->m_matrix->row[1]);
            CrashStartCall(&g_crashActionDirector, car, p->grindRacer->progress.slot, 0, 0);
        }
    } else if (p->grinding.active) {
        int s = p->grinding.level;
        if (s != -1)
            ScoreComboStep(&p->combo, COMBOSTEP_GRINDING, p->grindRacer, g_grindPoints[s], s);
        p->grinding.prevValue = p->grinding.value;
        p->grinding.prevLevel = p->grinding.level;
        p->grinding.stamp = p->grinding.owner->time;
        p->grinding.value = 0.0f;
        p->grinding.active = false;
        p->grinding.level = -1;
    }
}

// FUNCTION: 0x00197be0 ConfirmSlam
// Car a slams car b: registers the slam unless the last hit between the two (a slam, trading paint or grinding) is less than a
// second old, and flags it for the other consoles.
bool ConfirmSlam(CCarEntity *a, bool shunt, CCarEntity *b, float strength)
{
    CRacer *racerB = b->m_racer;
    CRacer *racerA = a->m_racer;
    if (racerA->progress.state == RACESTATE_FINISHED || racerB->progress.state == RACESTATE_FINISHED)
        return false;
    CRacer *contactA = RecentContact(&racerA->progress);
    CRacer *contactB = RecentContact(&racerB->progress);
    if (contactB == racerA || contactA == racerB)
        return false;
    SlamImpl((CSlotCar *)a, (CSlotCar *)b, strength, shunt);
    CRacer *ra = a->m_racer;
    if (ra->progress.kind == RACERKIND_NETWORK) {
        if (b->m_racer->progress.kind == RACERKIND_PLAYER) {
            NetFlagSet_A(&g_netSession, ra->progress.slot, shunt);
            return true;
        }
    }
    if (ra->progress.kind == RACERKIND_PLAYER) {
        CRacer *rb = b->m_racer;
        if (rb->progress.kind == RACERKIND_NETWORK)
            NetFlagSet_B(&g_netSession, rb->progress.slot, shunt);
    }
    return true;
}

// FUNCTION: 0x00197d20 ConfirmTradePaint
// Two cars trade paint: registers it unless the two have just done so or a slam that a gave or b took is less than a second
// old, and flags it for the network.
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, float strength, bool flag)
{
    CRaceProgress *q = &b->m_racer->progress;
    CRacer *racerA = a->m_racer;
    if (racerA->progress.state == RACESTATE_FINISHED || q->state == RACESTATE_FINISHED)
        return false;
    if (RecentContact(q) == racerA) {
        if (MarkWithin(&racerA->progress, &CRaceProgress::tradePaintTime))
            return false;
        if (q->TradedPaintWithin(1.0f))
            return false;
    }
    if (MarkWithin(&racerA->progress, &CRaceProgress::slamTime))
        return false;
    if (q->TookSlamWithin(1.0f))
        return false;
    TradingPaintImpl((CSlotCar *)a, (CSlotCar *)b, MeetArg(strength), MeetFlag(flag));
    CRacer *ra = a->m_racer;
    if (ra->progress.kind == RACERKIND_NETWORK) {
        if (b->m_racer->progress.kind == RACERKIND_PLAYER) {
            NetFlag08_A(&g_netSession, ra->progress.slot);
            return true;
        }
    }
    if (ra->progress.kind == RACERKIND_PLAYER) {
        CRacer *rb = b->m_racer;
        if (rb->progress.kind == RACERKIND_NETWORK)
            NetFlag08_B(&g_netSession, rb->progress.slot);
    }
    return true;
}

// CarsMeeting's third argument is never read, yet the game's callers pass it. It must be a struct with one member passed
// by value (SMeetArg, score/scoreprogress.h): the compiler would drop a plain float.

// The orientation matrix (four CVec4 rows, position in row 3) of a car.
static __forceinline CVec4 *CarMatrix(CCarEntity *car) { return car->m_matrix->row; }

// FUNCTION: 0x00197f90 CarsMeeting
// How car b meets car a, from their orientation matrices, as the messages of a slam name it (g_slamMsgOwn, combo.cpp):
// 1 = SHUNT, b runs into the back of a, both facing the same way (plays its sound); 2 = SIDESWIPE and 3 = T-BONE, the cars
// about at right angles; 0 = a plain SLAM.
int CarsMeeting(CCarEntity *b, CCarEntity *a, SMeetArg arg)
{
    float headingAngle = AngleBetween(&CarMatrix(b)[2], &CarMatrix(a)[2]);
    if (45.0f > headingAngle) {
        CVec4 diff;
        diff.v = _mm_sub_ps(CarMatrix(a)[3].v, CarMatrix(b)[3].v);
        if (kThirty > AngleBetween(&diff, &CarMatrix(b)[2])) {
            g_sfx.PlayShuntAtCar(a, b);
            return 1;
        }
    } else if (135.0f > headingAngle) {
        CVec4 *ma = CarMatrix(a);
        CVec4 *mb = CarMatrix(b);
        CVec4 diff;
        diff.v = _mm_sub_ps(mb[3].v, ma[3].v);
        diff.Normalise();
        float crossing = mb[0].Dot(ma[2]);              // how b's side points along a
        float side = diff.Dot(ma[0]);                   // on which side of a b is
        float deg = (PI / 2 - ATan2(crossing, Sqrt(1.0f - crossing * crossing))) * RAD_TO_DEG;
        static float s_parallelAngle = 25.0f;   // 0x0041A798
        if (s_parallelAngle > deg || deg > 180.0f - s_parallelAngle) {
            MATCH_VOLATILE union { float f;   // MATCH_VOLATILE: the sign bits must go through memory (ONLY-MATCHING)
 unsigned int u; } s;
            s.f = side;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float sign2 = s.f;
            s.f = crossing;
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
// In a crash battle, swaps the crash scores of the two racers if one of them took a score stealer.
bool CRacerEndBlock::SwapStolenScores(bool force, CRacer *racer)
{
    if (!SESSION_MODE()->IsCrashBattle())
        return false;
    CRacerEndBlock *other = &g_raceState.racers[racer->progress.slot == 0]->progress.finalScore;
    if (SESSION_MODE()->GetOnlineGameModeType() != ONLINETYPE_CRASH_COMPETITIVE || force || ((COnlineJointCrashMode *)SESSION_MODE())->m_resultsSent) {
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
                SESSION_MODE()->m_scoresSwapped = true;
                return true;
            }
        }
    }
    return false;
}

// The racer's crash multiplier from MultiplierKind's answer (CRASHFACTOR_) about the multiplier pickups
// (the game expands this at three sites).
static __forceinline void SetCrashMultiplier(CRacerEndBlock *e, int kind)
{
    switch (kind) {
    default:
        e->crashMultiplier = 1;
        break;
    case CRASHFACTOR_FOUR:
        e->crashMultiplier = CRASHMULTIPLIER_FOUR;
        break;
    case CRASHFACTOR_DOUBLE:
        e->crashMultiplier = CRASHMULTIPLIER_DOUBLE;
        break;
    case CRASHFACTOR_HALF:
        e->crashMultiplier = CRASHMULTIPLIER_HALF;
        break;
    }
}

// MultiplierKind with an empty partner (expanded in the single-racer path).
static __forceinline int SoloMultiplierKind(unsigned char a)
{
    if (a & CRASHPICKUP_HALF)
        return CRASHFACTOR_HALF;
    if (g_crashScore.m_cooperative)
        return CRASHFACTOR_NONE;
    if (a & CRASHPICKUP_FOUR_TIMES)
        return CRASHFACTOR_FOUR;
    return (a & CRASHPICKUP_DOUBLE) == CRASHPICKUP_DOUBLE ? CRASHFACTOR_DOUBLE : CRASHFACTOR_NONE;
}

// CrashScoreScale expanded (single-racer path).
static __forceinline int ScaleInline(int cash, int multiplier, int damage)
{
    int r = cash + damage;
    switch (multiplier) {                       // CB3FinishedScore::crashMultiplier
    case CRASHMULTIPLIER_FOUR:
        r = (int)((float)r * 4.0f);
        break;
    case CRASHMULTIPLIER_DOUBLE:
        r = (int)((float)r * 2.0f);
        break;
    case CRASHMULTIPLIER_HALF:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_crashScore.m_override != -1)
        r = g_crashScore.m_override;
    return r;
}

// FUNCTION: 0x00198390 ?FillCrashScore@@YAXPAUCRaceProgress@@@Z
// Fills the crash part of the racer's score (damage, cash, pickups, multiplier, total). When two racers crash for one common
// score (IsCooperative) the total waits until the other has finished, and then the other's multiplier and total are set too.
// In a crash battle SwapStolenScores exchanges the two scores if one of them took a score stealer; it returns at once in any
// other mode, so the call behind `swap` does nothing for a common score. The gotos must stay.
void FillCrashScore(CRaceProgress *p)
{
    CRacerEndBlock *e = (CRacerEndBlock *)p;
    CRacer *racer = p->racer;
    int slot = racer->progress.slot;
    CB3CrashScore *bs = &g_crashScore;
    if (racer->progress.kind != RACERKIND_NETWORK) {
        e->scoreStolen = bs->m_scoreStealer;
        CB3CrashScore *st = &g_crashScore;
        e->crashDamage = CrashDamageOf(st, slot);
        e->cashBonus = st->AwardTotal(slot);
        unsigned char pickups = 0;
        if (bs->m_multiplierPickups[slot][0])
            pickups = CRASHPICKUP_HALF;
        if (bs->m_multiplierPickups[slot][1])
            pickups |= CRASHPICKUP_DOUBLE;
        if (bs->m_multiplierPickups[slot][2])
            pickups |= CRASHPICKUP_FOUR_TIMES;
        if (bs->m_scoreStealer)
            pickups |= CRASHPICKUP_STEALER;
        e->crashPickups = pickups;
    }
    if (g_session && SESSION_MODE() && SESSION_MODE()->IsCooperative()) {
        CRacer *partner = g_raceState.racers[slot == 0];
        CRacerEndBlock *o = &partner->progress.finalScore;
        if (o->finishReason != FINISH_NONE) {
            SetCrashMultiplier(e, MultiplierKind(&g_crashScore, e->crashPickups, o->crashPickups));
            e->crashTotal = CrashScoreScale(e->crashDamage, e->cashBonus, e->crashMultiplier);
            SetCrashMultiplier(o, MultiplierKind(&g_crashScore, o->crashPickups, e->crashPickups));
            o->crashTotal = CrashScoreScale(o->crashDamage, o->cashBonus, o->crashMultiplier);
            if (g_onlineStage)
                goto done;
            goto swap;
        } else {
            e->crashMultiplier = 0;
            e->crashTotal = 0;
        }
    } else {
        SetCrashMultiplier(e, SoloMultiplierKind(e->crashPickups));
        e->crashTotal = ScaleInline(e->cashBonus, e->crashMultiplier, e->crashDamage);
        if (!g_onlineStage && (SESSION_MODE()->IsCooperative() || SESSION_MODE()->IsCrashBattle())) {
        swap:
            e->SwapStolenScores(false, p->racer);
        }
    }
done:
    e->carsCrashed = CarsCrashedBy(&g_crashScore, p->racer->progress.slot);
}

extern float g_oncomingMinSpeed;               // 0x003F73A8 (30.0)
extern float g_oncomingMinDistance;                // 0x003F73AC (10.0)
extern float g_oncomingBoostRate;              // 0x003F73B0 (0.3)
extern float g_driftMinSpeed;                  // 0x003F73B4 (30.0)
extern float g_driftMinDistance;                   // 0x003F73B8 (10.0)
extern float g_driftBoostRate;                 // 0x003F73BC (1.0)
extern int   g_oncomingAwards[];               // 0x003F74A0 (indexed by level; 100...)
extern int   g_driftAwards[];                  // 0x003F74B0

#pragma inline_depth(0)

// FUNCTION: 0x00196be0 ?CalculateScoreForOncoming@@YAXPAUCRaceProgress@@M@Z
// Per-frame Oncoming tracking: while the car qualifies the tracker accumulates (`dt` is a distance in metres) and feeds the
// boost bar; when it ends the pending award is paid out (points when the mode scores, and message AWARD_ONCOMING).
// Must stay here and in Drift and Air below: the m_showAward store through its own pointer, and the flag as `? 1 : 0`.
void CalculateScoreForOncoming(CRaceProgress *p, float dt)
{
    CRacer *racer = p->racer;
    p->oncoming.active = (racer->progress.inOncoming && racer->speed * kMpsToMph >= g_oncomingMinSpeed) ? 1 : 0;
    if (p->oncoming.active) {
        CThresholdTracker *tr = &p->oncoming;
        CThresholdTracker *t = ThresholdUpdate(tr, tr->value + dt);
        if (t->value > g_oncomingMinDistance) {
            if (p->oncomingPaid)
                p->boostBar.Add(g_oncomingBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_oncomingBoostRate);
            p->oncomingPaid = true;
        }
        return;
    }
    if (p->oncomingPaid) {
        if (p->oncoming.level >= 0) {
            int pts = g_oncomingAwards[p->oncoming.level];
            if (SESSION_MODE()->GetScoreModeFlags() & 1) {
                int n = (int)(float)pts;
                int *pa = &p->points;
                *pa += n;
                int *pb = &p->drivingPoints;
                *pb += n;
            }
            pts = g_oncomingAwards[p->oncoming.level];
            if (!g_game.IsCrashMode()) {
                if (p->combo.m_award > AWARD_ONCOMING) {
                    if (SESSION_MODE()->GetScoreModeFlags() & 1)
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                } else {
                    p->combo.m_forced = false;
                    if (!p->combo.m_racer->progress.crashing) {
                        if (!(SESSION_MODE()->GetScoreModeFlags() & 1))
                            pts = 0;
                        p->combo.m_award = AWARD_ONCOMING;
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                        p->combo.m_awardTime = p->combo.m_racer->progress.time;
                        bool *posted = &p->combo.m_showAward;
                        *posted = true;
                        p->combo.m_awardLevel = p->oncoming.level;
                    }
                }
            }
        }
        p->oncomingTotal += p->oncoming.value;
        if (p->oncoming.value > p->oncomingBest)
            p->oncomingBest = p->oncoming.value;
    }
    p->oncoming.prevValue = p->oncoming.value;
    p->oncoming.prevLevel = p->oncoming.level;
    p->oncoming.stamp = p->oncoming.owner->time;
    p->oncoming.value = 0.0f;
    p->oncoming.active = false;
    p->oncoming.level = -1;
    p->oncomingPaid = false;
}

#pragma inline_depth()

#pragma inline_depth(0)
// FUNCTION: 0x00196e10 ?CalculateScoreForDrift@@YAXPAUCRaceProgress@@M@Z
// Per-frame Drift tracking, the same as CalculateScoreForOncoming (message AWARD_DRIFT).
void CalculateScoreForDrift(CRaceProgress *p, float dt)
{
    CRacer *racer = p->racer;
    p->drift.active = (racer->drifting && racer->speed * kMpsToMph >= g_driftMinSpeed) ? 1 : 0;
    if (p->drift.active) {
        CThresholdTracker *tr = &p->drift;
        CThresholdTracker *t = ThresholdUpdate(tr, tr->value + dt);
        if (t->value > g_driftMinDistance) {
            if (p->driftPaid)
                p->boostBar.Add(g_driftBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_driftBoostRate);
            p->driftPaid = true;
        }
        return;
    }
    if (p->driftPaid) {
        if (p->drift.level >= 0) {
            int pts = g_driftAwards[p->drift.level];
            if (SESSION_MODE()->GetScoreModeFlags() & 1) {
                int n = (int)(float)pts;
                int *pa = &p->points;
                *pa += n;
                int *pb = &p->drivingPoints;
                *pb += n;
            }
            pts = g_driftAwards[p->drift.level];
            if (!g_game.IsCrashMode()) {
                if (p->combo.m_award > AWARD_DRIFT) {
                    if (SESSION_MODE()->GetScoreModeFlags() & 1)
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                } else {
                    p->combo.m_forced = false;
                    if (!p->combo.m_racer->progress.crashing) {
                        if (!(SESSION_MODE()->GetScoreModeFlags() & 1))
                            pts = 0;
                        p->combo.m_award = AWARD_DRIFT;
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                        p->combo.m_awardTime = p->combo.m_racer->progress.time;
                        bool *posted = &p->combo.m_showAward;
                        *posted = true;
                        p->combo.m_awardLevel = p->drift.level;
                    }
                }
            }
        }
        p->driftTotal += p->drift.value;
        if (p->drift.value > p->driftBest)
            p->driftBest = p->drift.value;
    }
    p->drift.prevValue = p->drift.value;
    p->drift.prevLevel = p->drift.level;
    p->drift.stamp = p->drift.owner->time;
    p->drift.value = 0.0f;
    p->drift.active = false;
    p->drift.level = -1;
    p->driftPaid = false;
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
// Per-frame air tracking, like CalculateScoreForOncoming: while the racer is airborne the
// tracker accumulates and, past g_airMinDistance, feeds the boost bar; on landing the level's
// points are paid (message AWARD_AIR) and a human player's pad gets the big-air jolt.
void CalculateScoreForAir(CRaceProgress *p, float dt)
{
    p->air.active = p->racer->airborne;
    if (p->air.active) {
        CThresholdTracker *tr = &p->air;
        CThresholdTracker *t = ThresholdUpdate(tr, tr->value + dt);
        if (t->value > g_airMinDistance) {
            if (p->airPaid)
                p->boostBar.Add(g_airBoostRate * dt);
            else
                p->boostBar.Add(t->value * g_airBoostRate);
            p->airPaid = true;
        }
        return;
    }
    if (p->airPaid) {
        if (p->air.level >= 0) {
            int pts = g_airAwards[p->air.level];
            if (SESSION_MODE()->GetScoreModeFlags() & 1) {
                int n = (int)(float)pts;
                int *pa = &p->points;
                *pa += n;
                int *pb = &p->drivingPoints;
                *pb += n;
            }
            pts = g_airAwards[p->air.level];
            if (!g_game.IsCrashMode()) {
                if (p->combo.m_award > AWARD_AIR) {
                    if (SESSION_MODE()->GetScoreModeFlags() & 1)
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                } else {
                    p->combo.m_forced = false;
                    if (!p->combo.m_racer->progress.crashing) {
                        if (!(SESSION_MODE()->GetScoreModeFlags() & 1))
                            pts = 0;
                        p->combo.m_award = AWARD_AIR;
                        p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
                        p->combo.m_awardTime = p->combo.m_racer->progress.time;
                        bool *posted = &p->combo.m_showAward;
                        *posted = true;
                        p->combo.m_awardLevel = p->air.level;
                    }
                }
            }
        }
        CRaceProgress *same = p;        // ONLY-MATCHING: a second pointer for the next line's add
        p->airTotal += same->air.value;
        p->numJumps++;
        if (p->air.value > p->airBest)
            p->airBest = p->air.value;
        CRacer *racer = p->racer;
        if (racer->progress.kind == RACERKIND_PLAYER && p->air.level >= 0
            && racer->progress.car->m_speed * kMpsToMph > kTwenty)
            g_game.input.Jolt(g_rumbleAirBigAirJoltType0Samll1Large, (char)racer->progress.playerIndex,
                              g_rumbleAirBigAirBaseJoltAmount00To10,
                              p->air.level * g_rumbleAirBigAirJoltTimeS, 0.0f,
                              g_rumbleAirBigAirFadeTimeS, 0xFFFF);
    }
    p->air.prevValue = p->air.value;
    p->air.prevLevel = p->air.level;
    p->air.stamp = p->air.owner->time;
    p->air.value = 0.0f;
    p->air.active = false;
    p->air.level = -1;
    p->airPaid = false;
}
#pragma inline_depth()

extern float g_tradeBoost;                     // 0x003F742C (3.0)
extern int   g_tradePoints;                    // 0x003F7438 (25)
extern int   g_boostingHitPoints;               // 0x003F7444 (15)

// FUNCTION: 0x001987a0
// Pays out Trading Paint between the cars a and b: the award with its points (ScoreComboStep) and a boost for both racers. If a ran
// into the back of b it is a NUDGE instead, and only `a`'s racer gets the boost. When it is no nudge and one of the two is an AI
// racer, the other a player, the AI racer sounds its horn half of the time. `flag` is never read; it and `m` must stay one-member
// structs passed by value.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg m, SMeetFlag flag)
{
    CRaceProgress *pa = &SLOT_RACER(a)->progress;
    CRaceProgress *pb = &SLOT_RACER(b)->progress;
    bool fromBehind = CarsMeeting((CCarEntity *)a, (CCarEntity *)b, m) == 1;
    int unit = g_tradePoints;
    CRacer *rb = SLOT_RACER(b);
    CScoreCombo *combo = &pa->combo;
    int points = unit;
    // ONLY-MATCHING: the volatile store of kind and the volatile read of points.
    int kind;
    *(MATCH_VOLATILE int *)&kind = COMBOSTEP_NUDGE;
    if (!fromBehind)
        kind = COMBOSTEP_TRADE_PAINT;
    int total = combo->m_racer->progress.boostBar.m_boosting
        ? *(MATCH_VOLATILE int *)&points + g_boostingHitPoints : points;
    ScoreComboStep(combo, kind, rb, total, 0);
    float boost = g_tradeBoost;
    if (!g_game.IsCrashMode()) {
        float v = (pa->boostBar.m_bonus + pa->boostBar.m_multiplier) * boost;
        if (g_session && SessionMode())
            v *= SessionMode()->GetBoostEarnScale();
        // The end of CBoostBar::Add (0x17A530). Must go through a bar pointer.
        CBoostBar *bar = &pa->boostBar;
        bar->m_earned += v;
        bar->m_fill += v;
        if (bar->m_fill > bar->m_size)
            bar->m_fill = bar->m_size;
    }
    if (!fromBehind)
        pb->boostBar.Add(g_tradeBoost);
    pa->tradePaintTime = pa->time;
    pb->tradePaintTime = pb->time;
    pb->contactRacer = SLOT_RACER(a);
    pb->contactTime = pb->time;
    pa->contactRacer = SLOT_RACER(b);
    pa->contactTime = pa->time;
    if (!fromBehind) {
        CRacer *ra = SLOT_RACER(a);
        if (ra->progress.kind == RACERKIND_PLAYER && SLOT_RACER(b)->progress.kind == RACERKIND_AI)
            SLOT_RACER(b)->progress.Behaviour().StartHornSignal(HORNCHANCE_HALF);
        else if (ra->progress.kind == RACERKIND_AI && SLOT_RACER(b)->progress.kind == RACERKIND_PLAYER)
            ra->progress.Behaviour().StartHornSignal(HORNCHANCE_HALF);
    }
    return true;
}

// ---- Tailgating (0x1959A0) and its tuning ---------------------------------------------------------
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#define g_scoreRacers IN_OBJECT(g_world, 0x12b7a8, CRacer *(*)[])  // 0x0073A1A8 g_raceState.racers
#define g_scoreNumRacers IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C (g_raceState+0x18)
extern float g_tailgateMaxDistance;        // 0x003F75B4 (15.0) tailgating: maximum distance (m)
extern float g_tailgateConeAngle;        // 0x003F75BC (15.0) tailgating: maximum angle off the car ahead (deg)
extern float g_tailgateBoostRate;        // 0x003F75C0 (15.0) tailgating: boost per second
extern float g_tailgateMinTime;        // 0x003F75C4 (0.5) tailgating: time behind before boost is paid (s)
extern const unsigned g_hornPatterns[16];             // 0x003A2638 of the horn, not of lights (CAIBehaviour::StartHornSignal)
extern int   g_nextHornPattern;                        // 0x004A1E24

// A per-racer value tracker closes its sample: the value becomes the previous one.
static __forceinline void ScoreTrackerClose(CThresholdTracker *t)
{
    *(int *)&t->prevValue = *(int *)&t->value;
    t->prevLevel = t->level;
    *(int *)&t->stamp = *(int *)&t->owner->time;
    t->value = 0.0f;
    t->active = false;
    t->level = -1;
}

// FUNCTION: 0x001959a0 ?DetectAndScoreTailgating@@
// The nearest other racer ahead (1.5..15 m, faster than 60 mph, within 15 deg of its heading). Staying behind
// the same one for 0.5 s pays boost dt*15 a frame (CBoostBar::Add). A car ahead that is not a player's is marked as tailgated: if it
// crashes, that is a Psyche Out (UpdateTakeDownStats). An AI driver behind a player sounds its horn (CAIBehaviour::StartHornSignal
// written out, without its chance). Losing or changing the car ahead (more than 0.3 s after the last frame behind the old one) pays
// the tailgate award (0x199460) and restarts the tracker. The forms `!(limit >= x)` must stay.
void DetectAndScoreTailgating(CRaceProgress *p)
{
    int best = -1;
    float bestDist = g_tailgateMaxDistance;
    bool found = false;
    float dist = 0.0f;
    for (int i = 0; i < g_scoreNumRacers; i++) {
        CRacer *other = g_scoreRacers[i];
        CRacer *me = p->racer;
        if (other == me)
            continue;
        if (60.0f > SLOT_CAR(i)->m_speed * kMpsToMph)
            continue;
        CVec4 d;
        d.v = _mm_sub_ps(other->Position().v, me->Position().v);
        dist = d.NormaliseLength();
        if (!(bestDist >= dist) || !(dist > 1.5f))
            continue;
        if (!(g_tailgateConeAngle >= AngleBetween(&other->At(), &d)))
            continue;
        best = i;
        bestDist = dist;
        found = true;
    }
    int cur = p->tailgateSlot;
    if (cur != best) {
        if (p->time > p->tailgating.stamp + 0.3f) {
            // ONLY-MATCHING: the game stores a 0 on the stack here and never reads it.
            int unusedZero = 0;
            CONV_EXPOSE(unusedZero);
            if (cur != -1) {
                // ONLY-MATCHING: the test decides nothing (the same pointer or 0).
                CRacer *was = g_scoreRacers[cur] ? g_scoreRacers[cur] : 0;
                was->progress.tailgated = false;
            }
            if (p->tailgating.active)
                ScoreTailgateAward(&p->combo, &p->tailgating);
            ScoreTrackerClose(&p->tailgating);
            p->tailgateSlot = best;
        }
    } else if (best != -1) {
        CThresholdTracker *t = ThresholdUpdate(&p->tailgating, p->tailgating.value + g_frameTime);
        if (t->value >= g_tailgateMinTime) {
            if (p->tailgating.active) {
                // MATCH_VOLATILE: the frame time must be read first (ONLY-MATCHING, as in 0x197260).
                p->boostBar.Add(*(MATCH_VOLATILE float *)&g_frameTime * g_tailgateBoostRate);
                if (found) {
                    CRacer *ahead = g_scoreRacers[p->tailgateSlot];
                    if (ahead->progress.kind != RACERKIND_PLAYER) {
                        ahead->progress.tailgated = true;
                    } else {
                        CRacer *me = p->racer;
                        if (me->progress.kind == RACERKIND_AI && !me->progress.Behaviour().m_hornSignal
                            && !(me->progress.Behaviour().m_hornTime > 0.0f)) {
                            unsigned pattern = g_hornPatterns[g_nextHornPattern];
                            g_nextHornPattern = (g_nextHornPattern + 1) & 15;
                            float time = 0.5f + (g_aiRandom.Float() * 2.5f);
                            me->progress.Behaviour().m_hornStep = 0.05f;   // must stay before the pattern
                            me->progress.Behaviour().m_hornPattern = pattern;
                            me->progress.Behaviour().m_hornSignal = true;
                            me->progress.Behaviour().m_hornTime = time;
                        }
                    }
                }
            } else {
                p->tailgating.active = true;
            }
        }
    }
    if (p->tailgating.active && p->tailgateSlot != -1 && g_scoreRacers[p->tailgateSlot]->progress.crashing) {
        ScoreTrackerClose(&p->tailgating);
        p->tailgateSlot = -1;
    }
}

// ---- 0x192EA0 CB3Score::Prepare --------------------------------
// Called by CB3RaceCar::Prepare (0x18D707) for each racer's score block (racer+0x10D0): sets up the finished-score record, the
// racer back pointer (+0xC8), the boost bar, the combo, the value trackers and all the times and flags behind them.
#include "score/boostbar.h"
#include "camera/cameratuning.h"
#include "world/eventdata.h"
#include "gamemodes/gamemode.h"
#include "game/b3game.h"

// The category minima of the value trackers.
extern float g_airMinima[];     // 0x003F7550
extern float g_oncomingMinima[];     // 0x003F7560
extern float g_driftMinima[];     // 0x003F7570
extern float g_fastBoostMinima[];     // 0x003A4A0C
extern float g_nearMissMinima[];     // 0x003F75A4
extern float g_rubbingMinima[];     // 0x003F758C
extern float g_tailgateMinima[];     // 0x003F7580
extern float g_grindMinima[];     // 0x003F7598

// Sets up a value tracker of the racer: its thresholds, their number and what it measures.
static __forceinline void InitScoreEvt(CRaceProgress *owner, CThresholdTracker &t, float *minima, int kind, unsigned char count)
{
    t.owner = owner;
    t.thresholds = minima;
    t.count = count;
    t.kind = kind;
    t.value = 0.0f;
    *(int *)&t.stamp = *(int *)&owner->time;    // read again for every tracker (the game does not cache it)
    t.prevValue = 0.0f;
    t.active = false;
    t.level = -1;
    t.prevLevel = -1;
}
// Zeroes a table of eight ints. ONLY-MATCHING: counted in bytes, so that each table gets a zero of its own.
static __forceinline void ClearLapTable(int *table)
{
    for (int at = 0; at < 8 * (int)sizeof(int); at += sizeof(int))
        *(int *)((char *)table + at) = 0;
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
    CB3FinishedScore::Prepare((short)slot);
    // ONLY-MATCHING: the test decides nothing (the same pointer or 0).
    racer = g_raceState.racers[slot] ? g_raceState.racers[slot] : 0;
    boostBar.Reset();
    ScoreComboAttach(&combo, racer);
    int standingStart = !g_game.current->mode->HasRollingStart();
    startTime = -1.0f;
    timeLeft = -1.0f;
    cleanDistance = 0.0f;
    lapStart = -1.0f;
    lapTime = 0.0f;
    lapStartTime = 0.0f;
    facingBackwards = false;
    crashBreakerUsed = false;
    lapTimesFull = false;
    timeLimit = -1.0f;
    perfectLap = false;
    lastLapPerfect = false;
    burnoutLap = false;
    lastLapBurnout = false;
    lapLeadTime = -1.0f;
    numGatesPassed = 0;
    state = standingStart;              // RACESTATE_ROLLING_START or RACESTATE_STANDING_START
    MoveFrom().v = _mm_setzero_ps();
    MoveTo().v = _mm_setzero_ps();
    ClearLapTable(gateTimes);
    lastHit.m_hitWall = false;
    lastHit.m_byTraffic = false;
    lastHit.m_wallSurface = 0;
    lastHit.m_hitter = 0;
    lastHit.m_racer = 0;
    ClearLapTable(crashesPerLap);
    lapCrashes = 0;
    crashTime = -1.0f;
    resetTime = -1.0f;
    int *sp = &previousSplit;           // the split cursors: previousSplit, splitFrac, split, lapIndex
    if (racer->progress.slice < 0 || g_raceState.numSplits <= 0) {
        sp[3] = -1;
        sp[2] = -1;
        sp[0] = -1;
    } else {
        sp[2] = racer->progress.slice;
        sp[1] = *(int *)&racer->progress.sliceFrac;
        sp[0] = sp[2];
        sp[3] = (sp[2] < g_raceState.numSplits / 2 + 1) - 1;        // in the second half of the course: before the start line, -1
    }
    InitScoreEvt(this, air, g_airMinima, 0, 4);
    airPaid = false;
    numJumps = 0;
    InitScoreEvt(this, oncoming, g_oncomingMinima, 1, 4);
    oncomingPaid = false;
    InitScoreEvt(this, drift, g_driftMinima, 2, 4);
    driftPaid = false;
    InitScoreEvt(this, fastBoost, g_fastBoostMinima, 7, 3);
    numNearMisses = 0;
    nearMissChain = 0;
    m3D4 = 0;
    m3D8 = 0.0f;
    nearMissUpdateTime = 0.0f;
    nearMissTime = -1.0f;
    nearMissChainEndTime = -1.0f;
    for (int i = 0; i < 8; i++) {
        nearCars[i] = 0xFF;
        nearCarTimes[i] = 0.0f;
        nearCarArmed[i] = false;
    }
    InitScoreEvt(this, nearMiss, g_nearMissMinima, 6, 4);
    numCrashEscapes = 0;
    for (int i = 0; i < 6; i++) {
        nearWreck[i] = false;
        wreckLeftTime[i] = -1.0f;
        crashEscapeTime[i] = -1000.0f;
        crashEscapeKind[i] = 0;
        crashEscapeHeight[i] = -1.0f;
        crashEscapeDistance[i] = -1.0f;
    }
    slams = 0;
    slamBoost = 0.0f;
    slamTime = -1.0f;
    slamsTaken.count = 0;
    slamsTaken.total = 0.0f;
    slamsTaken.when = -1.0f;
    slamsTaken.lastWasShunt = false;
    slamKind = 0;
    lastTakedown = 0;
    contactRacer = 0;
    contactTime = -1.0f;
    for (int i = 0; i < 6; i++) {
        takedownTimes[i] = -1.0f;
        takedownAftertouch[i] = false;
        takedownPsycheOut[i] = false;
    }
    m4FC = false;
    takedownTime = -1.0f;
    m504 = false;
    m505 = false;
    takenDown = false;
    wasTakenDown = false;
    takedownCredit = 0;
    takenDownBy = 0;
    for (int i = 0; i < 6; i++) {
        touchTimes[i] = -1.0f;
        contactTimers[i] = 0.0f;
        contactStart[i] = -1.0f;
        touchedBefore[i] = false;
        touching[i] = false;
    }
    InitScoreEvt(this, rubbing, g_rubbingMinima, 3, 3);
    rubbingSlot = -1;
    rubbedTime = -1.0f;
    propHits = 0;
    propHitTime = -1.0f;
    propChain = 0;
    bestPropChain = 0;
    InitScoreEvt(this, tailgating, g_tailgateMinima, 4, 3);
    tailgateSlot = -1;
    tailgated = false;
    for (int i = 0; i < 6; i++)
        revengeDue[i] = false;
    revengeTaken = false;
    tradePaintTime = -1.0f;
    InitScoreEvt(this, grinding, g_grindMinima, 5, 3);
    nonFatalHitTime = -1.0f;
    livesLeft = -1;
    carHealth = 1.0f;
    isGrinding = false;
    grindRacer = 0;
    takedownDenied = false;
    youWereLucky = false;
    m5E7 = false;
    signatureTakedowns = 0;

    // distance from the lap gate to the last split
    CVec4 pos(lapGate->gate->pos.v);
    unsigned char flag;
    unsigned short found = 0xFF;
    unsigned short idx = 0xFF;
    CRoadSegView *h = 0;
    CRoadSeg *seg = 0;
    if ((pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f) && g_trackDataTables[5] > 0) {
        FindClosestAILaneSegment(&h, &idx, &flag, (CWorldPos *)&pos);
        if (h) {
            unsigned short node = idx;       // WalkLanesToFindPosition walks its own copy, as in UpdateCurrentAILaneSegment 0x174960
            seg = (CRoadSeg *)WalkLanesToFindPosition(idx, (unsigned)h, &node, (CWorldPos *)&pos);
            found = node;
            ((CRoadSegView *)seg)->GetFwdFrac(node, (CWorldPos *)&pos);
        }
    }
    // The game has no `if (seg)` here: with no road found near the gate it reads through the null segment (low memory,
    // harmless on the Xbox). Kept as the game's code; a port must guard it (seg == 0 skips the store).
    // MATCH_VOLATILE on `found`: ONLY-MATCHING.
    int gateSplit = NodeSplitOf((const SSplitSeg *)seg, *(MATCH_VOLATILE unsigned short *)&found);
    distanceOffset = SplitDist(g_raceState.numSplits - 1) - SplitDist(gateSplit);
    g_game.current->mode->m_scoresSwapped = false;
    return true;
}

// ---- CB3Score::Update (0x1935F0, ScoreUpdate below) and its detectors --------------------------------------------------
#include "vehicle/vehiclesim.h"     // CVehicle::SetForwardSpeed 0x1204C0, ActivateCrashBreaker 0x119C90
#include "vehicle/poolcar.h"
#include "ai/aiplanner.h"          // CAIPlanner::Reset 0x179760

struct CB3HUDManager;
extern CB3HUDManager  g_hudManager;                                     // 0x0054F900
void __stdcall HudSetAllStates(CB3HUDManager *hud);              // 0x00053620 (hudmanager.cpp)
#define g_scoreNumSplits IN_OBJECT(g_world, 0x12b788, int *)  // 0x0073A188 g_raceState.numSplits
#define g_scoreNumPlayerCars IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90 local player cars
#define g_scorePlayerCars IN_OBJECT(g_world, 0x59490, CVehicle (*)[])  // 0x00667E90 two of them
#define g_burningLapLogic IN_OBJECT(g_game, 0x2d9ec, CB3StageLogic *)  // 0x004D4B8C the burning lap's rules, which alone pay for fast boosting
extern int   g_fastBoostPoints[];                  // 0x003A4A00 points per level of fast boosting

// Tells a player's camera about something that happened (through a base reference, so the call stays virtual).
#define NOTIFY_CAMERA(player, what, context) static_cast<CStateMachine &>(g_playerFlows[player]).Notify(what, context)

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
extern const unsigned g_hornPatterns[16];             // 0x003A2638
extern int   g_nextHornPattern;                        // 0x004A1E24
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#include "traffic/trafficcar.h"     // g_nearTraffic 0x649A8E, g_numNearTraffic 0x649B3C, g_trafficDrivers 0x625FB0

static inline float ToMph(float v) { return v * kMpsToMph; }   // 0x38994C

// The award message for a finished near-miss chain; the chain's level must be
// read again at the end. inline_depth(0) keeps Max (0x11510) a call, as in the game; that is why the mode is read by a macro.
#pragma inline_depth(0)
static __forceinline void PostNearMissAward(CRaceProgress *p, int pts, int msg)
{
    if (g_game.IsCrashMode())
        return;
    if (p->combo.m_award > msg) {
        if (SESSION_MODE()->GetScoreModeFlags() & 1)
            p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
    } else {
        p->combo.m_forced = false;
        if (!p->combo.m_racer->progress.crashing) {
            if (!(SESSION_MODE()->GetScoreModeFlags() & 1))
                pts = 0;
            p->combo.m_award = msg;
            p->combo.m_awardValue = Max(pts, p->combo.m_awardValue);
            *(int *)&p->combo.m_awardTime = *(int *)&p->combo.m_racer->progress.time;
            bool *posted = &p->combo.m_showAward;
            *posted = true;
            p->combo.m_awardLevel = p->nearMiss.level;
        }
    }
}
#pragma inline_depth()

static __forceinline void AddDrivingPoints(CRaceProgress *p, int pts)
{
    if (SessionMode()->GetScoreModeFlags() & 1) {
        int n = (int)(float)pts;
        ProgressTotalPoints(p) += n;        // must go through the accessor
        p->drivingPoints += n;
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

// Read-only views of the racer and the traffic car, with accessors for the same reason.
struct SNearPoint
{
    union { __m128 v; struct { float x, y, z, w; }; };

    float X() const { return x; }
    float Z() const { return z; }
};
// A car's matrix.
struct SNearMatrix
{
    SNearPoint left, up, at, pos;

    const SNearPoint &GetLeft() const { return left; }
    const SNearPoint &GetAt() const { return at; }
    const SNearPoint &GetPos() const { return pos; }
};
// The box around a car.
struct SNearBox
{
    SNearPoint max, min;                // the model's box in its own space

    const SNearPoint &GetMax() const { return max; }
    const SNearPoint &GetMin() const { return min; }
};
// A car's model, for its box.
struct SNearModel
{
    char     pad000[0xE80];
    SNearBox box;                       // +0xE80

    const SNearBox &GetBox() const { return box; }
};
#define MODEL_BOX(model) (&((const SNearModel *)(model))->box)
// The racer's car.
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
// corner/edge distance under g_nearTrafficMargin. Must stay: one `centre` for both cars, one `toEdge` for the four edge tests,
// `hi` before `lo` for the racer but not for the traffic car.
bool DetectNormalNearMiss(CRaceProgress *p, CB3TrafficVehicle *tc)
{
    const SNearCar *car = (const SNearCar *)p->racer;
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
    SNearVec2 ownSide(car->GetMatrix().GetLeft().X(), car->GetMatrix().GetLeft().Z());      // own axes, scaled to half axes below
    SNearVec2 ownAhead(car->GetMatrix().GetAt().X(), car->GetMatrix().GetAt().Z());
    SNearVec2 own(centre.X() * ownSide.X() + centre.Y() * ownAhead.X() + car->GetMatrix().GetPos().X(),
        centre.X() * ownSide.Y() + centre.Y() * ownAhead.Y() + car->GetMatrix().GetPos().Z());
    ownSide *= half.X();
    ownAhead *= half.Y();
    SNearVec2 lo2(traffic->model->GetBox().GetMin().X(), traffic->model->GetBox().GetMin().Z());
    SNearVec2 hi2(traffic->model->GetBox().GetMax().X(), traffic->model->GetBox().GetMax().Z());
    SNearVec2 ext2 = hi2 - lo2;
    SNearVec2 half2 = ext2 * 0.5f;
    centre = half2 + lo2;
    SNearVec2 itsSide(traffic->GetMatrix().GetLeft().X(), traffic->GetMatrix().GetLeft().Z());      // the traffic car's axes
    SNearVec2 itsAhead(traffic->GetMatrix().GetAt().X(), traffic->GetMatrix().GetAt().Z());
    SNearVec2 other(centre.X() * itsSide.X() + centre.Y() * itsAhead.X() + traffic->GetMatrix().GetPos().X(),
        centre.X() * itsSide.Y() + centre.Y() * itsAhead.Y() + traffic->GetMatrix().GetPos().Z());
    itsSide *= half2.X();
    itsAhead *= half2.Y();
    SNearVec2 toOther = other - own;
    float reach = g_nearTrafficMargin + (half.GetLength() + half2.GetLength());
    if (reach < toOther.GetLength())
        return false;
    if (0.0f > DotProduct(toOther, ownSide))                   // own axes towards the traffic car
        ownSide *= -1.0f;
    if (0.0f > DotProduct(toOther, ownAhead))
        ownAhead *= -1.0f;
    if (DotProduct(toOther, itsSide) >= 0.0f)                  // its axes towards us
        itsSide *= -1.0f;
    if (DotProduct(toOther, itsAhead) >= 0.0f)
        itsAhead *= -1.0f;
    SNearVec2 gap = (itsSide + itsAhead) - (ownSide + ownAhead);    // nearest corner to nearest corner
    gap += toOther;
    SNearVec2 toEdge;                                          // from the nearest point of the edge tested (one for all four arms)
    float best = gap.GetSquaredLength();
    float alongItsAhead = DotProduct(gap, itsAhead);
    if (alongItsAhead >= 0.0f) {
        alongItsAhead /= itsAhead.GetSquaredLength();
        toEdge = gap - itsAhead * alongItsAhead;
        float squared = toEdge.GetSquaredLength();
        if (best > squared)
            best = squared;
    } else {
        float alongItsSide = DotProduct(gap, itsSide);
        if (alongItsSide >= 0.0f) {
            alongItsSide /= itsSide.GetSquaredLength();
            toEdge = gap - itsSide * alongItsSide;
            float squared = toEdge.GetSquaredLength();
            if (best > squared)
                best = squared;
        }
    }
    float alongOwnAhead = DotProduct(gap, ownAhead);
    if (0.0f > alongOwnAhead) {
        alongOwnAhead /= ownAhead.GetSquaredLength();
        toEdge = gap - ownAhead * alongOwnAhead;
        float squared = toEdge.GetSquaredLength();
        if (best > squared)
            best = squared;
    } else {
        float alongOwnSide = DotProduct(gap, ownSide);
        if (0.0f > alongOwnSide) {
            alongOwnSide /= ownSide.GetSquaredLength();
            toEdge = gap - ownSide * alongOwnSide;
            float squared = toEdge.GetSquaredLength();
            if (best > squared)
                best = squared;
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
// Up to 8 traffic cars seen near. A car that was near
// and has been left behind counts one near miss: boost g_nearMissBoost (the inlined CBoostBar::Add),
// points count*20, the chain's tracker steps up its level. The chain ends 5 s after the last one
// or below 30 mph and pays g_nearMissAwards[level] (message AWARD_NEAR_MISS). The gotos must stay.
void DetectAndScoreNearMiss(CRaceProgress *p)
{
    float mph = ToMph(p->racer->speed);
    int slot = p->racer->progress.slot;
    int n = g_numNearTraffic[slot];
    for (int k = 0; k < n; k++) {
        unsigned char id = g_nearTraffic[slot][k];
        CB3TrafficVehicle *tc = &g_trafficDrivers[id];
        if (!DetectNormalNearMiss(p, tc))
            continue;
        CB3TrafficVehicle *leader = tc->m_leader;
        if (leader)
            id = leader->m_index;
        if (!(mph >= g_nearMissMinSpeed))
            continue;
        int i;
        for (i = 0; i < 8; i++)
            if (p->nearCars[i] == id) {
                p->nearCarTimes[i] = p->time;
                goto next;
            }
        for (i = 0; i < 8; i++)
            if (p->nearCars[i] == 0xFF) {
                p->nearCars[i] = id;
                p->nearCarTimes[i] = p->time;
                goto arm;
            }
        {                                               // full: replace the oldest one older than the last frame
            float t = p->nearMissUpdateTime;
            i = -1;
            for (int j = 0; j < 8; j++)
                if (t > p->nearCarTimes[j]) {
                    t = p->nearCarTimes[j];
                    i = j;
                }
            if (i < 0)
                continue;
        }
        p->nearCars[i] = id;
        p->nearCarTimes[i] = p->time;
    arm:
        p->nearCarArmed[i] = true;
    next:;
    }
    if (p->nearMissChain != 0 && (p->nearMissTime + g_nearMissChainTime < p->time || mph < g_nearMissChainMinSpeed)) {
        p->nearMissChainEndTime = p->time;
        p->nearMissChain = 0;
        signed char lvl = p->nearMiss.level;
        if (lvl >= 0) {
            AddDrivingPoints(p, g_nearMissAwards[lvl]);
            PostNearMissAward(p, g_nearMissAwards[p->nearMiss.level], AWARD_NEAR_MISS);
        }
        ScoreTrackerClose(&p->nearMiss);
    }
    for (int i = 0; i < 8; i++) {
        if (p->nearCars[i] == 0xFF)
            continue;
        if (p->nearMissUpdateTime > p->nearCarTimes[i] && p->nearCarArmed[i]) {
            p->nearCarArmed[i] = false;
            p->nearMissChain++;
            p->numNearMisses++;
            float boost = g_nearMissBoost;
            do {                                                            // (AddBoost's form)
                if (g_session) {
                    CB3StageLogic *m = SessionMode();
                    if (m && (m->GetOfflineGameModeType() == OFFLINETYPE_CRASH || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE ||
                              m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE))
                        break;
                }
                float add = (p->boostBar.m_bonus + p->boostBar.m_multiplier) * boost;
                if (g_session && SessionMode())
                    add = SessionMode()->GetBoostEarnScale() * add;
                CBoostBar *bar = &p->boostBar;                              // the end of CBoostBar::Add
                bar->m_earned += add;
                bar->m_fill += add;
                if (bar->m_fill > bar->m_size)
                    bar->m_fill = bar->m_size;
            } while (0);
            AddDrivingPoints(p, p->nearMissChain * g_nearMissPoints);
            CThresholdTracker *tr = &p->nearMiss;                           // ThresholdUpdate 0x192D20 inlined
            float v = (float)p->nearMissChain;
            p->nearMiss.active = true;                                      // must be stored through p
            ThresholdUpdateInl(tr, v);
            p->nearMissTime = p->time;
        }
        if (p->nearCars[i] != 0xFF && p->nearCarTimes[i] + 1.0f < p->nearMissUpdateTime)
            p->nearCars[i] = 0xFF;
    }
    p->nearMissUpdateTime = p->time;
}

// ---- The rubbing and crash-escape detectors ------------------------------
extern float g_crashEscapeRadius;             // 0x003F73D4 (8.0) crash escape: how near the wreck must be, by the centres or the bumpers (m)
extern float g_crashEscapeInterval;             // 0x003F73D8 (1.0) crash escape: time after leaving the wreck (s)
extern float g_crashEscapeClearTime;             // 0x003F73DC (3.0) crash escape: time between two escapes of one slot (s)
extern float g_crashEscapeMinSpeed;             // 0x003F73E0 (70.0) crash escape: minimum speed (mph)
extern float g_crashEscapeBoost;             // 0x003F73E4 (120.0) crash escape: boost
extern float g_rubbingMinTime;             // 0x003F73F0 (0.3) rubbing: contact time before it counts (s)
extern float g_rubbingBoost;             // 0x003F73F4 (15.0) rubbing: boost per second
extern float g_maxCrashWaitTimeNoSlam;             // 0x003F7408 (0.5) how long the contact timer is kept after the contact (s)
extern int   g_rubbingAwards[];           // 0x003F74CC (5, 10, 15) rubbing points by grade
struct SNearTrafficLists                      // the start of the entity table: the traffic cars near each racer's slot
{
    unsigned char ids[6][16];
    unsigned char counts[6];            // +0x60
};
#define g_nearTrafficLists IN_OBJECT(g_world, 0x3c910, SNearTrafficLists *)  // 0x0064B310
#define g_trafficCarsById IN_OBJECT(g_world, 0x123490, CPoolCar *(*)[])  // 0x00731E90 traffic cars by id

// False in the crash events (CB3Game::IsCrashMode written out), which pay no boost. Must stay __forceinline.
static __forceinline bool ModePaysBoost()
{
    if (g_session) {
        CB3StageLogic *m = SessionMode();
        if (m && (m->GetOfflineGameModeType() == OFFLINETYPE_CRASH || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE))
            return false;
    }
    return true;
}
// The inlined CBoostBar::Add of the detectors: (bonus + multiplier) * boost * mode scale into earned and fill.
static __forceinline void AddBoost(CRaceProgress *p, float boost)
{
    if (!ModePaysBoost())
        return;
    float add = (p->boostBar.m_bonus + p->boostBar.m_multiplier) * boost;
    if (g_session && SessionMode())
        add = SessionMode()->GetBoostEarnScale() * add;
    p->boostBar.m_earned += add;        // through p, not through a CBoostBar pointer: must stay
    p->boostBar.m_fill += add;
    if (p->boostBar.m_fill > p->boostBar.m_size)
        p->boostBar.m_fill = p->boostBar.m_size;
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

// True when the time at `off` in the racer (SLAMMED_TIME or PAINT_TIME, < 0 = never) is within the last `window` seconds.
// The racer pointer must be read again at each use.
enum
{
    SLAMMED_TIME = offsetof(CRacer, progress.slamsTaken.when),
    PAINT_TIME   = offsetof(CRacer, progress.tradePaintTime),
};
#define RACER_TIME(progress, off) (*(const float *)((const char *)(progress)->racer + (off)))
static __forceinline bool CarHitWithin(const CRaceProgress *prog, int off, float window)
{
    if (0.0f > RACER_TIME(prog, off))
        return false;
    if (prog->racer->progress.time > RACER_TIME(prog, off) + window)
        return false;
    return true;
}

// FUNCTION: 0x00194a80 DetectNonSlamTakedowns
// Rubbing against another racer. Per racer i: while the cars touch and neither slammed the other or traded paint with it in the last
// second, the contact timer runs; UpdateTakeDownStats below reads it when a racer crashes (hence the name of this function).
// Past 0.3 s it counts as rubbing i: the tracker's time grows, its level steps up the table,
// boost 15/s goes into the bar. The first frame without contact pays the level's points and resets the tracker.
void DetectNonSlamTakedowns(CRaceProgress *p)
{
    bool found = false;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = ((CWorldRaceView *)&g_world)->race.racers[i];
        float *timer = &p->contactTimers[i];
        if (p->touching[i]) {
            float win = MaxF(1.0f, 1.0f);    // the game really takes the larger of two equal values
            CRacer *partnerA;                // our last partner, within the window
            if (p->contactTime == -1.0f)
                partnerA = 0;
            else if (p->time > p->contactTime + win)
                partnerA = 0;
            else
                partnerA = p->contactRacer;
            CRacer *partnerB;                // racer i's last partner, within the window
            if (racer->progress.contactTime == -1.0f)
                partnerB = 0;
            else if (racer->progress.time > racer->progress.contactTime + win)
                partnerB = 0;
            else
                partnerB = racer->progress.contactRacer;
            bool rammed = false;
            if (partnerB == p->racer) {
                if (CarHitWithin(&racer->progress, SLAMMED_TIME, 1.0f) || CarHitWithin(&racer->progress, PAINT_TIME, 1.0f))
                    rammed = true;
            }
            if (partnerA == racer && (CarHitWithin(p, SLAMMED_TIME, 1.0f) || CarHitWithin(p, PAINT_TIME, 1.0f))) {
                *timer = 0.0f;
            } else if (rammed) {
                *timer = 0.0f;
            } else {
                if (*timer == 0.0f)
                    p->contactStart[i] = p->time;
                *timer = *timer + g_timeStep;
                if (*timer >= g_rubbingMinTime) {
                    found = true;
                    p->rubbingSlot = i;
                }
            }
        } else if (*timer > 0.0f && p->time > p->touchTimes[i] + g_maxCrashWaitTimeNoSlam) {
            *timer = 0.0f;
        }
    }
    CRaceProgress *self = p;
    if (found) {
        // ONLY-MATCHING: the copy of p for this block, `old` as a reference, and the volatile reads.
        CRaceProgress *p = self;
        const float &old = p->rubbing.value;
        float g = *(MATCH_VOLATILE float *)&g_frameTime + old;
        p->rubbing.prevValue = old;
        p->rubbing.value = g;
        *(int *)&p->rubbing.stamp = *(int *)&(*(CRaceProgress *MATCH_VOLATILE *)&p->rubbing.owner)->time;
        signed char grade = p->rubbing.level;
        int n = p->rubbing.count;
        if (grade < n - 1 && n != 0) {
            const float *t = p->rubbing.thresholds + n;
            while (n != 0) {
                n--;
                t--;
                if (g >= *t) {
                    p->rubbing.prevLevel = grade;
                    p->rubbing.level = (signed char)n;
                    break;
                }
            }
        }
        AddBoost(p, *(MATCH_VOLATILE float *)&g_frameTime * g_rubbingBoost);
        p->rubbing.active = true;
        CRacer *victim = g_scoreRacers[p->rubbingSlot];
        if (victim->progress.kind == RACERKIND_AI)
            victim->progress.rubbedTime = victim->progress.time;
        return;
    }
    if (!p->rubbing.active)
        return;
    int grade = p->rubbing.level;
    if (grade != -1)
        ScoreComboStep(&p->combo, COMBOSTEP_RUBBING, g_scoreRacers[p->rubbingSlot],
                       g_rubbingAwards[grade], grade);
    p->rubbing.prevValue = p->rubbing.value;
    p->rubbing.prevLevel = p->rubbing.level;
    *(int *)&p->rubbing.stamp = *(int *)&p->rubbing.owner->time;
    p->rubbing.value = 0.0f;
    p->rubbing.active = false;
    p->rubbing.level = -1;
}

// Record the nearest distance to a wreck of the crash of racer idx (-1 = none).
static __forceinline bool NoteWreckDistance(CRaceProgress *p, int idx, float d)
{
    float &r = p->crashEscapeDistance[idx];
    if (r == -1.0f || r > d)
        r = d;
    return true;
}

// FUNCTION: 0x001965f0 DetectCrashNearMiss
// Is the wreck (matrix wreckMat, model box wreckBox) near us and not behind: flat centre distance under 8 + 20 m,
// 60 degrees either side of our heading; then within 8 m centre to centre or bumper to bumper (front/back
// points of both boxes along the headings). Keeps the nearest distance. `delta` and `offset` must be reused.
bool __stdcall DetectCrashNearMiss(CRaceProgress *p, int idx, const CMatrix *wreckMat, const SNearBox *wreckBox)
{
    CRacer *own = p->racer;
    CVec4 ownPos;
    ownPos.v = own->Position().v;
    CVec4 wreckPos;
    wreckPos.v = wreckMat->row[3].v;
    CVec4 delta = Vec4Sub(wreckPos, ownPos);
    delta.y = 0.0f;
    float dist = delta.NormaliseLength();
    if (dist > g_crashEscapeRadius + 20.0f)
        return false;
    CCarEntity *ownCar = SLOT_CAR(own->progress.slot);
    CVec4 heading = ownCar->m_direction;
    heading.y = 0.0f;
    heading.Normalise();
    if (0.5f > delta.Dot(heading))
        return false;
    if (g_crashEscapeRadius > dist)
        return NoteWreckDistance(p, idx, dist);
    const SNearBox *ownBox = MODEL_BOX(own->model);
    CVec4 offset;
    offset = own->At() * ownBox->min.z;                         // back / front bumper points
    CVec4 ownBack = Vec4Add(ownPos, offset);
    offset = own->At() * ownBox->max.z;
    CVec4 ownFront = Vec4Add(ownPos, offset);
    offset = wreckMat->row[2] * wreckBox->min.z;
    CVec4 wreckBack = Vec4Add(wreckPos, offset);
    offset = wreckMat->row[2] * wreckBox->max.z;
    CVec4 wreckFront = Vec4Add(wreckPos, offset);
    float gap;
    delta = Vec4Sub(ownBack, wreckBack);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return NoteWreckDistance(p, idx, gap);
    delta = Vec4Sub(ownBack, wreckFront);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return NoteWreckDistance(p, idx, gap);
    delta = Vec4Sub(ownFront, wreckBack);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return NoteWreckDistance(p, idx, gap);
    delta = Vec4Sub(ownFront, wreckFront);
    delta.y = 0.0f;
    if (g_crashEscapeRadius > (gap = delta.Length())) return NoteWreckDistance(p, idx, gap);
    return false;
}

// The game calls CVec4::Length (0x13C10) in the racer loop below (at 0x19560E) and has it inlined in the traffic loop, so
// this wrapper must stay `inline` and noinline.
inline __declspec(noinline) float CrashLengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00195490 DetectAndScoreCrashEscape
// Above 70 mph: rivals that crash (not by our takedown) and crashed traffic near us are tested with DetectCrashNearMiss. The arrays
// have one entry per racer's crash: a wrecked traffic car counts to the racer that crashed it (m_racerIndex), which may be us.
// One we were near and have left for 1 s is a crash escape: it is counted, pays boost 120 (inlined Add) and the award
// (ScoreCrashEscapeAward 0x199AB0); the next of the same entry not before 3 s. Below 70 mph all is forgotten.
void DetectAndScoreCrashEscape(CRaceProgress *p)
{
    CRacer *own = p->racer;
    float mph = ToMph(own->speed);
    int slot = own->progress.slot;
    int n = g_scoreNumRacers;
    char crashedByUs[8], isNear[8];
    for (int i = 0; i < n; i++)
        crashedByUs[i] = isNear[i] = 0;
    if (g_crashEscapeMinSpeed > mph) {
        for (int i = 0; i < g_scoreNumRacers; i++) {
            p->nearWreck[i] = false;
            p->wreckLeftTime[i] = -1.0f;
        }
        return;
    }
    int i;
    for (i = 0; i < g_scoreNumRacers; i++) {
        CCarEntity *car = SLOT_CAR(i);
        int idx = car->m_racerIndex;
        CRacer *racer = g_scoreRacers[i];
        if (idx == -1 || racer == p->racer || !racer->progress.crashing)
            continue;
        if (racer->progress.takenDownBy == p->racer) {
            crashedByUs[idx] = 1;
            continue;
        }
        if (!(p->time > p->crashEscapeTime[idx] + g_crashEscapeClearTime))
            continue;
        isNear[idx] = DetectCrashNearMiss(p, idx, (const CMatrix *)racer->matrix, MODEL_BOX(racer->model));
        if (!isNear[idx])
            continue;
        own = p->racer;
        float dy = racer->Position().y - own->Position().y;
        float d = CrashLengthOf(Vec4Sub(racer->Position(), own->Position()));
        if (3.0f > d && dy > 1.0f && 15.0f > dy) {
            p->crashEscapeHeight[idx] = dy;
            p->crashEscapeKind[idx] = ESCAPEKIND_RACER;
        }
    }
    for (int k = 0; k < g_nearTrafficLists.counts[slot]; k++) {
        CPoolCar *tc = g_trafficCarsById[g_nearTrafficLists.ids[slot][k]];
        int idx = ((CVehicle *)tc)->m_racerIndex;
        if (idx == -1 || !(p->time > p->crashEscapeTime[idx] + g_crashEscapeClearTime))
            continue;
        const CMatrix *m = ((CVehicle *)tc)->m_matrix;          // must be a local
        isNear[idx] = DetectCrashNearMiss(p, idx, m, MODEL_BOX((char *)tc->m_ownDef.model));
        if (!isNear[idx])
            continue;
        m = ((CVehicle *)tc)->m_matrix;                         // the game reads the pointer again after the call
        own = p->racer;
        float dy = m->row[3].y - own->Position().y;
        float d = Vec4Sub(m->row[3], own->Position()).Length();
        if (3.0f > d && dy > 1.0f && 15.0f > dy) {
            p->crashEscapeHeight[idx] = dy;
            p->crashEscapeKind[idx] = tc->m_type;
        }
    }
    for (i = 0; i < g_scoreNumRacers; i++) {
        float &left = p->wreckLeftTime[i];
        if (crashedByUs[i]) {
            left = -1.0f;
            p->crashEscapeTime[i] = p->time;
        } else {
            if (p->nearWreck[i] && !isNear[i])
                left = p->time;
            // MATCH_VOLATILE: `left` must be read again for the sum (ONLY-MATCHING).
            if (left >= 0.0f && p->time > *(MATCH_VOLATILE float *)&g_crashEscapeInterval + left) {
                left = -1.0f;
                p->crashEscapeTime[i] = p->time;
                p->numCrashEscapes++;
                AddBoost(p, g_crashEscapeBoost);
                ScoreCrashEscapeAward(&p->combo, i);
                p->crashEscapeKind[i] = 0;
                p->crashEscapeHeight[i] = -1.0f;
                p->crashEscapeDistance[i] = -1.0f;
            }
        }
        *(char *)&p->nearWreck[i] = isNear[i];
    }
}

// ONLY-MATCHING: ScoreUpdate must call these four through __forceinline wrappers; called straight, they and the functions
// below them get other calling conventions in the whole program.
static __forceinline int ScoreBreakersLeft(int slot)
{
    return CrashBreakerVehiclesRemaining(slot, &g_crashScore);
}
static __forceinline void ScoreRetire(CRacer *racer, int how)
{
    racer->Retire(how);
}
static __forceinline void ScoreGateA(CRaceProgress *s)
{
    CheckLapGate(s);
}

static __forceinline void ScoreCarCue(CVehicle *car)
{
    car->ActivateCrashBreaker();
}

// CScoreCombo::Post for the air award, expanded in place: like PostHere below, with the "counts score" bit alone, and
// the award's level stored behind it.
static __forceinline void PostAir(CScoreCombo *combo, int msg, int points, bool force, const signed char &level)
{
    if (g_game.IsCrashMode())
        return;
    if (combo->m_award > msg) {
        if (SessionMode()->GetScoreModeFlags() & 1)     // must be g_session here, not g_game.current (the same variable)
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_forced = force;
        if (!combo->m_racer->progress.crashing || force) {
            if (!(SessionMode()->GetScoreModeFlags() & 1))
                points = 0;
            combo->m_award = msg;
            combo->m_awardValue = Max(points, combo->m_awardValue);
            combo->m_awardTime = combo->m_racer->progress.time;
            combo->m_showAward = true;
            combo->m_awardLevel = level;
        }
    }
}

// FUNCTION: 0x001935f0 ?ScoreUpdate@@
// The score of one racer, once a frame. First its state: before a rolling start the car already goes at 50 mph, before a
// standing start it waits; when the world clock passes the start time, the race runs. While the racer drives, all the detectors above
// run; while it is crashed their trackers are cleared instead. Then the way driven, facing backwards,
// laps gained or lost over the start line, the boost bar and the award for speed over 120 mph while boosting.
void ScoreUpdate(CRaceProgress *progress)
{
    CRaceProgress *p = progress;                        // ONLY-MATCHING: the copy
    bool canRetire = true;
    ScoreComboUpdate(&p->combo);
    p->MoveTo() = p->racer->Position();
    if (0.0f > p->timeLimit)
        canRetire = false;
    if (p->racer->progress.kind == RACERKIND_NETWORK)
        canRetire = false;
    if (g_game.IsCrashMode()) {
        CCarEntity *car = SLOT_CAR(p->racer->progress.slot);
        if (car->m_crashed)
            canRetire = false;
    }
    switch (p->state) {
    case RACESTATE_ROLLING_START: {                              // before a rolling start (offline races and road rage)
        bool roadRage = SessionMode()->GetOnlineGameModeType() == ONLINETYPE_ROAD_RAGE;
        float now = g_worldTime;
        if ((roadRage && p->isPursuer && p->startTime >= 0.0f && 3.0f >= p->startTime - now)
            || ((!roadRage || !p->isPursuer) && p->startTime >= 0.0f)) {
            // As soon as there is a start time (for the pursuers of the online Road Rage three seconds before it, but the
            // online modes never come here) the car rolls at 50 mph; until GO the computer drives a player's car.
            if (p->racer->progress.driveStage == DRIVESTAGE_GRID) {
                CCarEntity *car = SLOT_CAR(p->racer->progress.slot);
                ((CVehicle *)car)->SetForwardSpeed(kr50MilesPerHour);
                CRacer *racer = p->racer;
                if (racer->progress.kind == RACERKIND_PLAYER && racer->progress.aiControlled != 1) {
                    racer->progress.aiControlled = true;
                    racer->progress.LastDriveDir().v = _mm_setzero_ps();
                    racer->progress.Planner().Reset();
                }
                p->racer->progress.driveStage = DRIVESTAGE_RACING;
                now = g_worldTime;
            }
            float raceTime;
            if (now > p->startTime) {                  // the start time has passed: GO
                CRacer *racer = p->racer;
                if (racer->progress.kind == RACERKIND_PLAYER) {
                    if (racer->progress.aiControlled) {
                        racer->progress.aiControlled = false;
                        racer->progress.car->m_crashResistance = 1.0f;
                        if (racer->progress.car->m_powerslide == 4)
                            racer->progress.car->m_powerslide = 0;
                    }
                    NOTIFY_CAMERA(p->racer->progress.playerIndex, CAMEVENT_IN_GAME, 0);
                    now = g_worldTime;
                }
                raceTime = now - p->startTime;
                p->state = RACESTATE_RACING;
            } else {
                if (1.4f >= p->startTime - now)
                    HudSetAllStates(&g_hudManager);
                p->awardedRank = p->rank;
                raceTime = 0.0f;
            }
            p->time = raceTime;
            if (p->lapStart == -1.0f)
                ProgressStartLap(p);
        } else {
            p->racer->progress.visible = false;
            p->time = 0.0f;
            p->awardedRank = p->rank;
        }
        break;
    }
    case RACESTATE_STANDING_START:                             // before a standing start: online and in crash events
        if (p->startTime >= 0.0f && g_worldTime > p->startTime) {
            if (p->racer->progress.driveStage == DRIVESTAGE_GRID)
                p->racer->progress.driveStage = DRIVESTAGE_RACING;
            p->time = g_worldTime - p->startTime;
            p->state = RACESTATE_RACING;
            ProgressStartLap(p);
        } else {
            HudSetAllStates(&g_hudManager);
            p->awardedRank = p->rank;
            p->time = 0.0f;
        }
        break;
    case RACESTATE_RACING:
        p->time = g_worldTime - p->startTime;
        p->lapTime = p->time - p->lapStartTime;
        if (p->lapStart == -1.0f)
            ProgressStartLap(p);
        else if (p->numGatesPassed >= p->numGates)
            ScoreGateA(p);
        else
            CheckNextGate(p);
        break;
    default:
        p->boostBar.Update(p->racer);
        return;
    }
    if (canRetire && p->time >= p->timeLimit && p->finishReason == FINISH_NONE)
        ScoreRetire(p->racer, FINISH_OUT);

    // On the road: while crashed drop everything that was being counted, else look for each kind of award.
    CRacer *racer = p->racer;
    // ONLY-MATCHING: canRetire decides nothing here, both arms are the same value.
    if ((canRetire ? racer->progress.driveStage : racer->progress.driveStage) != 0) {
        CVec4 moved = Vec4Sub(p->MoveTo(), p->MoveFrom());  // this frame
        if (racer->progress.crashing || racer->progress.stoppedCrashing) {
            CalculateScoreForTakedowns(p);
            for (int k = 0; k < 8; k++)
                p->nearCars[k] = 0xFF;
            p->nearMissChain = 0;
            p->propChain = 0;
            p->airPaid = false;
            p->oncomingPaid = false;
            p->driftPaid = false;
            p->tailgated = false;
            int who = p->tailgateSlot;
            if (who != -1) {
                CRacer *was = g_scoreRacers[who];
                was->progress.tailgated = false;
                p->tailgateSlot = -1;
            }
#if defined(_M_IX86) && _MSC_VER < 1400
            // ONLY-MATCHING: does the same as the plain loop below.
            if (g_scoreNumRacers > 0) {
                enum { TOUCHING = offsetof(CRaceProgress, touching), TIMERS = offsetof(CRaceProgress, contactTimers) };
                char *gone = (char *)p + TOUCHING;
                float *time = p->contactTimers;
                int back = -TOUCHING - (int)p;      // walker + back = the racer's number
                do {
                    gone[(int)offsetof(CRaceProgress, nearWreck) - TOUCHING] = 0;
                    time[((int)offsetof(CRaceProgress, wreckLeftTime) - TIMERS) / 4] = -1.0f;
                    *time = 0.0f;
                    *gone = 0;
                    gone[(int)offsetof(CRaceProgress, touchedBefore) - TOUCHING] = 0;
                    time++;
                    gone++;
                    char *at = gone ? gone : gone;
                    if ((int)at + back >= g_scoreNumRacers)
                        break;
                } while (true);
            }
#else
            for (int i = 0; i < g_scoreNumRacers; i++) {
                p->nearWreck[i] = false;
                p->wreckLeftTime[i] = -1.0f;
                p->contactTimers[i] = 0.0f;
                p->touching[i] = false;
                p->touchedBefore[i] = false;
            }
#endif
            ScoreTrackerClose(&p->air);
            ScoreTrackerClose(&p->oncoming);
            ScoreTrackerClose(&p->drift);
            ScoreTrackerClose(&p->rubbing);
            ScoreTrackerClose(&p->tailgating);
            ScoreTrackerClose(&p->grinding);
            ScoreTrackerClose(&p->nearMiss);
        } else {
            float len = moved.Length();
            p->cleanDistance += len;
            DetectNonSlamTakedowns(p);                     // 0x194A80
            DetectAndScoreNearMiss(p);                          // 0x194EE0
            DetectAndScoreCrashEscape(p);                       // 0x195490
            DetectAndScoreTailgating(p);                        // 0x1959A0
            ScoreWindowAwards(p);
            UpdateGrinding(p);
            ScorePositionAwards(p);
            CalculateScoreForAir(p, len);
            CalculateScoreForOncoming(p, len);
            CalculateScoreForDrift(p, len);
            CalculateScoreForTakedowns(p);
            // the chain of prop hits ends "Prop Hit Chain time" after the last one
            if (p->time > p->propHitTime + g_propHitChainTime)
                p->propChain = 0;
        }
        // The way driven, whether the car faces backwards, and a lap gained or lost when it crosses the start line.
        racer = p->racer;
        if (!racer->progress.stoppedCrashing)
            p->distanceDriven = moved.Length() + p->distanceDriven;
        p->facingBackwards = false;
        if (racer->progress.roadSegment) {
            const CVec4 *road = &racer->progress.RoadDirection(), *ahead = &racer->At();
            if (-0.7f > road->Dot(*ahead))                                  // 0x39B264
                p->facingBackwards = true;
            int pos = racer->progress.slice;
            if (pos >= 0 && g_scoreNumSplits > 0) {
                int *split = &p->previousSplit;             // the split cursors, as in Prepare
                int old = split[0];
                split[2] = pos;
                split[1] = *(int *)&racer->progress.sliceFrac;
                if (old > g_scoreNumSplits * 3 / 4 + 1) {
                    if (p->split < g_scoreNumSplits / 4 + 1)
                        p->lapIndex++;
                } else if (old < g_scoreNumSplits / 4 + 1 && p->split > g_scoreNumSplits * 3 / 4 + 1) {
                    p->lapIndex--;
                }
                p->previousSplit = p->split;
            }
        }
    }
    p->boostBar.Update(racer);

    // Boosting at more than 120 mph: count the time, and pay for it when it ends (Burning Lap).
    bool fast = false;
    bool boosting = p->boostBar.m_boosting;
    if (!boosting) {
        p->burnoutLap = boosting;
    } else {
        CCarEntity *car = SLOT_CAR(p->racer->progress.slot);
        if (car->m_speed * kMpsToMph > 120.0f) {                      // faster than 120 mph
            // MATCH_VOLATILE: the frame time must be read first (ONLY-MATCHING, as in 0x1959A0)
            ThresholdUpdateInl(&p->fastBoost, *(MATCH_VOLATILE float *)&g_frameTime + p->fastBoost.value);
            p->fastBoost.active = true;
            fast = true;
        }
    }
    if (!fast) {
        if (!p->racer->progress.crashing && g_session && SessionMode() == &g_burningLapLogic &&
            p->fastBoost.active && p->fastBoost.level >= 0) {
            int pts = g_fastBoostPoints[p->fastBoost.level];
            AddDrivingPoints(p, pts);
            pts = g_fastBoostPoints[p->fastBoost.level];
            PostAir(&p->combo, AWARD_GREAT_BOOSTING, pts, false, p->fastBoost.level);
        }
        *(int *)&p->fastBoost.prevValue = *(int *)&p->fastBoost.value;
        p->fastBoost.prevLevel = p->fastBoost.level;
        *(int *)&p->fastBoost.stamp = *(int *)&p->fastBoost.owner->time;
        p->fastBoost.value = 0.0f;
        p->fastBoost.active = false;
        p->fastBoost.level = -1;
    }
    for (int i = 0; i < g_scoreNumRacers; i++) {
        p->touchedBefore[i] = p->touching[i];
        p->touching[i] = false;
    }
    p->MoveFrom() = p->MoveTo();
    // Crash events: a player who has wrecked enough cars gets the crashbreaker, once.
    if (g_session && SessionMode()) {
        CB3StageLogic *m = SessionMode();
        if (m->GetOfflineGameModeType() == OFFLINETYPE_CRASH || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || m->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE) {
            racer = p->racer;
            if (ScoreBreakersLeft(racer->progress.slot) <= 0 && !p->crashBreakerUsed) {
                racer = p->racer;
                if (racer->progress.kind == RACERKIND_PLAYER && racer->progress.crashing) {
                    int idx = racer->progress.playerIndex;
                    CVehicle *car = idx < g_scoreNumPlayerCars ? &g_scorePlayerCars[idx] : 0;
                    ScoreCarCue(car);
                    p->crashBreakerUsed = true;
                }
            }
        }
    }
}

// ---- The end of a lap ----
#include "core/maths.h"
extern float g_perfectLapBoost;          // 0x003F7424 (120.0) boost for a perfect lap
extern int   g_perfectLapPoints;         // 0x003F7468 (500)
extern float g_burnoutLapBoost;          // 0x003F7428 (240.0) boost for a burnout lap
extern int   g_burnoutLapPoints;         // 0x003F747C (1000)
extern int   g_lapLeadPoints;           // 0x003F7484 (250) leading at the end of a lap (message AWARD_LAP_LEADER)
#define g_lapEliminatorLogic IN_OBJECT(g_game, 0x2da38, CB3StageLogic *)  // 0x004D4BD8 the eliminator's rules

// One lap award (Perfect Lap or Burning Lap): a boost, points when the mode scores, and the message.
static __forceinline void LapAward(CRaceProgress *p, float boost, const int *points, int msg)
{
    p->boostBar.Add(boost);
    int v = *points;
    if (g_game.current->mode->GetScoreModeFlags() & 1) {
        int pts = (int)(float)v;
        ProgressTotalPoints(p) += pts;
        p->drivingPoints += pts;
    }
    p->combo.Post(msg, *points, 1, false);
}

// FUNCTION: 0x00194600 ?ScoreLapEvent@@
// Called by CheckLapGate when the racer crosses the lap gate: records the lap time and the best lap, the
// lap's medal, the two lap awards, advances the lap; at the last lap ends the racer's race (FINISH_FINISHED, or FINISH_LOST on
// a point-to-point course if it had retired; the eliminator, a remote racer and a crash still running are left alone), otherwise
// the leader of an offline race that is not Road Rage gets message AWARD_LAP_LEADER. Clears the gate counter.
void __stdcall ScoreLapEvent(CRaceProgress *p)
{
    *(int *)&p->lapTimes[p->lap] = *(int *)&p->lapTime;
    p->crashesPerLap[p->lap] = p->lapCrashes;
    p->lapStartTime = p->time;
    int lap;
    if (p->lapTimesFull) {
        lap = p->lap;
        if (lap == p->bestLap)
            p->bestLap = -1;
    } else {
        lap = p->lap;
        p->lapsCompleted++;
        if (lap == 0) {
            p->bestLapTime = p->lapTimes[0];
            p->bestLap = lap;
        }
    }
    if (p->bestLapTime > p->lapTimes[lap]) {
        p->bestLapTime = p->lapTimes[lap];
        p->bestLap = lap;
    }
    const float *medals = p->lapTimeTargets;
    if (medals) {
        float t = TruncateTimeToHundredths(p->lapTime);
        int tier = 3;
        const float *threshold = medals + 3;
        do {
            threshold--;
            tier--;
            if (*threshold >= t) {
                int cur = p->lapTimeMedal;
                if (tier > cur || cur == MEDAL_NONE) {
                    p->lapTimeMedal = tier;
                    break;
                }
            }
        } while (tier != 0);
    }
    if (p->perfectLap) {
        p->lastLapPerfect = true;
        LapAward(p, g_perfectLapBoost, &g_perfectLapPoints, AWARD_PERFECT_LAP);
    } else
        p->lastLapPerfect = false;
    if (p->burnoutLap) {
        p->lastLapBurnout = true;
        LapAward(p, g_burnoutLapBoost, &g_burnoutLapPoints, AWARD_BURNING_LAP);
    } else
        p->lastLapBurnout = false;

    int n = ++p->lap;
    if (p->numLaps > 0 && n >= p->numLaps) {
        if (!(g_game.IsCrashMode() && p->racer->progress.crashing)
            && !(g_game.current && g_game.current->mode == &g_lapEliminatorLogic)
            && p->racer->progress.kind != RACERKIND_NETWORK) {
            CRacer *racer = p->racer;
            if (racer->progress.retired) {
                if (p->finishReason == FINISH_NONE && g_raceState.pointToPoint)
                    racer->Retire(FINISH_LOST);
            } else if (p->finishReason == FINISH_NONE)
                racer->Retire(FINISH_FINISHED);
        }
    } else if (p->rank == 1 && g_raceState.numRacers > 1 && g_game.current && g_game.current->mode
               && !g_game.current->mode->IsRoadRage() && !g_onlineStage) {
        int v = g_lapLeadPoints;
        if (g_game.current->mode->GetScoreModeFlags()) {
            int pts = (int)(float)v;
            ProgressTotalPoints(p) += pts;
            p->drivingPoints += pts;
        }
        p->combo.Post(AWARD_LAP_LEADER, g_lapLeadPoints, -1, false);
        p->lapLeadTime = p->time;
    }
    if (p->lap >= 8) {
        p->lap = 0;
        p->lapTimesFull = true;
    }
    p->lapCrashes = 0;
    p->numGatesPassed = 0;
    p->perfectLap = true;
    if (p->boostBar.m_boosting)
        p->burnoutLap = true;
    g_game.current->mode->OnRaceCarStartNewLap(p->racer);
}

// ---- Slams ----
#include "ai/aituning.h"
extern float g_slamBoost;        // 0x003F73EC (.data, 360): added to the slam counters' totals
extern int   g_slamPoints[4];           // 0x003F7448 (.data, 20 x4): combo points by meeting kind (CarsMeeting)
extern int   g_superSlamPoints[4];       // 0x003F7458 (.data, 30 x4): the same for a "weak" victim
// g_boostingHitPoints 0x3F7444 (added while the attacker boosts) and the horn patterns
// g_hornPatterns 0x3A2638 / g_nextHornPattern 0x4A1E24 are declared above.

static inline CRacer *SlotRacer(CSlotCar *c) { return ((CCarEntity *)c)->m_racer; }

// The message to the player's camera (1 / 2 = shunted / was shunted, 4 / 3 = slammed / was slammed, with the side of the hit; no
// camera state answers these four) and the sound of the hit, for one car if a player here drives it. The player's camera must be
// asked for in each arm, without a shared local.
static __forceinline void SlamAnnounce(CSlotCar *who, int kindFlag, int kindSide, const CVec4 &pos, CSlotCar *mine,
                                       CSlotCar *other, bool shunt)
{
    if (SlotRacer(who)->progress.kind == RACERKIND_PLAYER) {
        if (shunt) {
            NOTIFY_CAMERA(SlotRacer(who)->progress.playerIndex, kindFlag, 0);
            g_sfx.PlayShunt(pos, (CCarEntity *)mine, (CCarEntity *)other);
        } else {
            NOTIFY_CAMERA(SlotRacer(who)->progress.playerIndex, kindSide, (int)&((CCarEntity *)other)->m_steerAwaySide);
            g_sfx.PlaySlam(pos, (CCarEntity *)mine, (CCarEntity *)other);
        }
    }
}

// FUNCTION: 0x001989a0 SlamImpl
// A slam by `other` (the attacker) on `mine` (the victim): each player here who is in it hears it
// (0x140480 for a shunt, else 0x140610). The attacker's
// combo gets a slam with points by how the cars met (more if the victim was weak: less than 3 s back from a crash, or below 70 mph),
// its slam counters and boost grow: by the size of the smallest bar over the level + 1, scaled by the bar and the mode and
// capped at the bar's size. The victim loses the same unit times its multiplier. Each records the other and the time
// (read by the takedown detectors). An AI victim of a human gets angrier and nine times in ten
// sounds its horn. `strength` (0 to 1; 0 for a slam that another console reports) scales the anger.
// Must stay: SlotRacer() asked for again at each use, and the order of the reads and stores.
bool SlamImpl(CSlotCar *other, CSlotCar *mine, float strength, bool shunt)
{
    float s = strength;
    CVec4 pos;
    pos.v = SlotRacer(other)->Position().v;
    CRacer *rO = SlotRacer(other);
    CRaceProgress *pM = &SlotRacer(mine)->progress;
    SlamAnnounce(other, 1, 4, pos, mine, other, shunt);
    SlamAnnounce(mine, 2, 3, pos, mine, other, shunt);
    float slamBoost = g_slamBoost;              // only for the two totals below; the boost paid is `fill`
    bool weak = false;
    if (SlotRacer(mine)->progress.stoppedCrashing || pM->resetTime + 3.0f > pM->time
        || 70.0f > ((CCarEntity *)mine)->m_speed * kMpsToMph)
        weak = true;
    int kind = CarsMeeting((CCarEntity *)other, (CCarEntity *)mine, MeetArg(strength));
    CRacer *rMine = SlotRacer(mine);
    CScoreCombo *combo = &rO->progress.combo;
    combo->m_slamWeakVictim = weak;
    combo->m_slamKind = kind;
    bool bonus = combo->m_racer->progress.boostBar.m_boosting;
    combo->m_slamBoosting = bonus;
    int points = weak ? g_superSlamPoints[kind] : g_slamPoints[kind];
    if (bonus)
        points += g_boostingHitPoints;
    ScoreComboStep(combo, COMBOSTEP_SLAM, rMine, points, -1);
    // the three values must be read before the first store
    int given = rO->progress.slams;
    float total = rO->progress.slamBoost + slamBoost;
    float when = rO->progress.time;
    rO->progress.slams = given + 1;
    rO->progress.slamBoost = total;
    rO->progress.slamTime = when;
    rO->progress.slamsTaken.lastWasShunt = shunt;
    float fill = g_boostBarSizes[0] / (float)(rO->progress.boostBar.m_level + 1);
    if (!g_game.IsCrashMode()) {
        fill = (rO->progress.boostBar.m_bonus + rO->progress.boostBar.m_multiplier) * fill;
        if (g_session) {
            CB3StageLogic *mode = SessionMode();
            if (mode)
                fill = mode->GetBoostEarnScale() * fill;
        }
        rO->progress.boostBar.m_earned += fill;
        float stored = rO->progress.boostBar.m_fill + fill;
        rO->progress.boostBar.m_fill = stored;
        if (stored > rO->progress.boostBar.m_size)
            rO->progress.boostBar.m_fill = rO->progress.boostBar.m_size;
    }
    rO->progress.slamKind = kind;
    rO->progress.contactRacer = SlotRacer(mine);
    rO->progress.contactTime = rO->progress.time;
    // the victim's tally of slams taken; must be written through one pointer
    CRaceProgress::SSlamTally *tally = &pM->slamsTaken;
    int slammed = tally->count;
    // ONLY-MATCHING: the victim's race time (pM->time) read through the tally pointer, before the stores
    float raceTime = *(float *)((char *)tally + ((int)offsetof(CRaceProgress, time) - (int)offsetof(CRaceProgress, slamsTaken)));
    tally->count = slammed + 1;
    tally->total = slamBoost + tally->total;
    tally->when = raceTime;
    tally->lastWasShunt = shunt;
    if (!pM->boostBar.m_full && !pM->boostBar.m_infinite) {
        float unit = g_boostBarSizes[0] / (float)(pM->boostBar.m_level + 1);
        float v = pM->boostBar.m_fill - unit * pM->boostBar.m_multiplier;
        pM->boostBar.m_fill = v;
        if (0.0f >= v) {
            pM->boostBar.m_fill = 0.0f;
            if (pM->boostBar.m_boosting && !pM->boostBar.m_locked)
                pM->boostBar.m_boostRelease = true;
        }
    }
    pM->slamKind = kind;
    pM->contactRacer = SlotRacer(other);
    pM->contactTime = pM->time;
    CRacer *rM = SlotRacer(mine);
    if (rM->progress.kind == RACERKIND_AI && SlotRacer(other)->progress.kind == RACERKIND_PLAYER) {
        float rage = rM->progress.aggressionGain * s + rM->progress.aggression;
        rM->progress.aggression = rage;
        if (rage > rM->progress.maxAggression)
            rM->progress.aggression = rM->progress.maxAggression;
        if (!rM->progress.Behaviour().m_hornSignal && !(rM->progress.Behaviour().m_hornTime > 0.0f)) {
            if (!(0.1f > g_aiRandom.Float())) {
                unsigned line = g_hornPatterns[g_nextHornPattern];   // the victim sounds its horn
                g_nextHornPattern = (g_nextHornPattern + 1) & 0xF;
                float r = g_aiRandom.Float();
                rM->progress.Behaviour().m_hornStep = 0.05f;
                rM->progress.Behaviour().m_hornPattern = line;
                rM->progress.Behaviour().m_hornSignal = true;
                rM->progress.Behaviour().m_hornTime = r * 2.5f + 0.5f;
            }
        }
    }
    CRacer *rO2 = SlotRacer(other);
    if (rO2->progress.kind == RACERKIND_PLAYER)
        rO2->progress.Behaviour().m_hit = true;
    return true;
}

// The tables that ScoreComboStep (0x19A050) reads: explained in combo.cpp, which holds the messages; the points are at the end of
// this file.
extern const unsigned char g_comboRepeatMsg[];      // 0x003A4AEC
extern const unsigned char g_comboRepeatMsgSlam[];  // 0x003A4AF8
extern int g_comboRepeatPoints[];                   // 0x003F75DC
extern int g_comboRepeatPointsSlam[];               // 0x003F7604
extern const unsigned char g_comboEventMsg[];       // 0x003A4B04
extern const unsigned char g_slamMsgOwn[];          // 0x003A4B14
extern const unsigned char g_slamMsgVictim[];       // 0x003A4B28

extern float g_takedownContactMin;      // 0x003F740C (0.5): contact time with a rival that counts for a takedown

// Notes the crash of the racer owning `p` as a takedown of every rival that had it in contact (the contact timer over 0.5 s) or
// was tailgating it (a Psyche Out), within 160 m: the rival's takedown time for this slot and its flags (aftertouch, Psyche Out).
// CalculateScoreForTakedowns pays it. The other racer of its last hit (contactRacer, within a second, also when `p` gave that hit)
// gets the time without a flag, and the crash record's other racer the time and the aftertouch flag, when it is a crashing player
// here who steered the wreck into this one.
// The game reads m_aftertouched even when the slot is out of range (a null car).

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
void __stdcall UpdateTakeDownStats(CRaceProgress *p, CRaceResult *record)
{
    p->takenDownBy = 0;
    p->takenDown = false;
    p->wasTakenDown = false;
    int i = 0;
    if (g_scoreNumRacers > 0) {
      float *contact = p->contactTimers;
      do {
        CRacer *r = g_scoreRacers[i];
        if (*contact > g_takedownContactMin
            || (p->tailgated && r->progress.tailgateSlot == p->racer->progress.slot)) {
            CRacer *me = p->racer;
            if (krScoreValue160 * krScoreValue160 > TakeDownLengthSq(Vec4Sub(r->Position(), me->Position()))) {
                bool psycheOut = p->tailgated;
                if (r->progress.state != RACESTATE_FINISHED && !r->progress.racer->progress.crashing) {
                    int s = me->progress.slot;
                    r->progress.takedownTimes[s] = r->progress.time;
                    r->progress.takedownAftertouch[s] = false;
                    r->progress.takedownPsycheOut[s] = psycheOut;
                }
            }
        }
        i++;
        contact++;
      } while (i < g_scoreNumRacers);
    }
    if (p->contactTime != -1.0f && !(p->time > p->contactTime + g_maxCrashWaitTime)
        && p->contactRacer) {
        CRacer *o = p->contactRacer;
        CRacer *me = p->racer;
        if (krScoreValue160 * krScoreValue160 > TakeDownLengthSq(Vec4Sub(o->Position(), me->Position()))) {
            o->progress.takedownCredit = me;
            if (o->progress.state != RACESTATE_FINISHED && !o->progress.racer->progress.crashing) {
                int s = p->racer->progress.slot;
                o->progress.takedownTimes[s] = o->progress.time;
                o->progress.takedownAftertouch[s] = false;
                o->progress.takedownPsycheOut[s] = false;
            }
        }
    }
    if (record) {
        CRacer *r = ((CAwardTracker *)record)->m_racer;
        if (r && r->progress.crashing && r->progress.kind == RACERKIND_PLAYER) {
            int n = r->progress.playerIndex;
            CVehicle *car = n < g_scoreNumPlayerCars ? &g_scorePlayerCars[n] : 0;
            if (car->m_aftertouched && r->progress.state != RACESTATE_FINISHED) {
                int s = p->racer->progress.slot;
                r->progress.takedownTimes[s] = r->progress.time;
                r->progress.takedownAftertouch[s] = true;
                r->progress.takedownPsycheOut[s] = false;
            }
        }
    }
}

// ---- The data of the takedown award (CAwardTracker::Credit 0x1994D0, combo.cpp) ----
#include "camera/tracktables.h"         // FindTrackIndex 0x158640, GetTrackRegion 0x1586A0
#include "traffic/trafficcar.h"         // g_trafficDrivers 0x625FB0
#include "world/trafficsystem.h"        // g_trafficSystem
#include "world/worldstream.h"          // CWorldStream::SectionOfB 0x19CEE0

extern int   g_takedownPoints;          // 0x003F746C (1000) a takedown
extern int   g_revengePoints;           // 0x003F7470 (350) the revenge bonus
extern int   g_psycheOutPoints;        // 0x003F7474 (150) a Psyche Out (message 0xA9)
extern int   g_aftertouchTakedownPoints;      // 0x003F7478 (250) an aftertouch takedown
extern float g_doubleTakedownWindow;    // 0x003F7410 (1.0) s between takedowns for a double takedown
extern float g_takedownSpreeWindow;    // 0x003F7414 (30.0) s for a takedown spree
extern int   g_takedownChainPoints[10];  // 0x003F7508 [0..3] double takedown, [4..7] spree, [8..9] double revenge
extern const unsigned char g_aftertouchMessages[5];   // 0x003A4B38 of aftertouch takedowns

// The signature takedowns: places and traffic cars. Both are explained in combo.cpp, which holds the tables.
struct STakedownZone
{
    CgsID         track;                // +0x00 the track id (compared with g_raceState.trackIdLo/Hi)
    unsigned char msg;                  // +0x08
    unsigned char sectionMin;           // +0x09
    unsigned char sectionMax;           // +0x0A
    unsigned char pad[5];
};
extern const STakedownZone g_takedownZones[67];  // 0x003A4BC0
struct STakedownCar
{
    int region;                         // +0x00 GetTrackRegion
    int variant;                        // +0x04 the load it must carry, < 0 = any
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
float g_doubleTakedownWindow = 1.0f;                     // 0x003F7410
float g_takedownSpreeWindow = 30.0f;                    // 0x003F7414
float g_doubleRevengeWindow = 60.0f;                             // 0x003F7418
float g_propHitChainTime = 2.0f;                              // 0x003F741C
float g_propHitBoost = 3.0f;                            // 0x003F7420
float g_perfectLapBoost = 120.0f;                         // 0x003F7424
float g_burnoutLapBoost = 240.0f;                         // 0x003F7428
float g_tradeBoost = 3.0f;                               // 0x003F742C
int g_propHitPoints = 10;                             // 0x003F7430
int g_rubbingPoints = 5;                                   // 0x003F7434
int g_tradePoints = 25;                                  // 0x003F7438
int g_boostStartPoints = 50;                                  // 0x003F743C
int g_crashEscapePoints = 100;                                 // 0x003F7440
int g_boostingHitPoints = 15;                             // 0x003F7444
int g_slamPoints[4] = { 20, 20, 20, 20 };                // 0x003F7448
int g_superSlamPoints[4] = { 30, 30, 30, 30 };            // 0x003F7458
int g_perfectLapPoints = 500;                             // 0x003F7468
int g_takedownPoints = 1000;                             // 0x003F746C
int g_revengePoints = 350;                               // 0x003F7470
int g_psycheOutPoints = 150;                            // 0x003F7474
int g_aftertouchTakedownPoints = 250;                          // 0x003F7478
int g_burnoutLapPoints = 1000;                            // 0x003F747C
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
float g_distanceMedalSilver = 7.0f;                              // 0x003F75D4 (this and the next: entries 1 and 2 of the three registered at 0x3F75D0)
float g_distanceMedalGold = 12.0f;                             // 0x003F75D8
int g_comboRepeatPoints[10] = { 0, 0, 0, 0, 20, 30, 20, 30, 20, 50 }; // 0x003F75DC (two per kind, kinds 0 and 1 are empty)
int g_comboRepeatPointsSlam[10] = { 0, 0, 0, 0, 40, 50, 30, 40, 50, 75 }; // 0x003F7604
int g_noMercyPoints = 0;                                   // 0x004A1E2C
// ==== end of data ====
