// Score combo: the award messages of a racer (takedowns, crash escapes, tailgating, the stunts of a crash, rubbing, grinding, trading
// paint, nudges and slams, and repeats of them on the same or another rival) and the points that go with them. The object is the
// per-racer score combo at CRacer+0x11F4 (include/score/combo.h).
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
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "score/combo.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "core/defs.h"

// The file's own constants, in the game's order. Their readers are not known.
const float krComboQuarter = 0.25f;     // 0x003A4AE0
const float krComboOne     = 1.0f;      // 0x003A4AE4
const float krComboEight   = 8.0f;      // 0x003A4AE8
inline float UnplacedConstants496(float r) { return r * krComboQuarter + r * krComboOne + r * krComboEight; }

#include "core/inobject.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/snapshotbuffer.h"
#include "game/memoryblock.h"
#include "app/racetask.h"
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"
#include "gamemodes/memorymanagerxbox.h"
#include "core/conv.h"
#include "core/valuedb.h"
#include "ai/aibehaviour.h"
#include "vehicle/raceposition.h"
#include <float.h>
#include "world/entitymgr.h"
#include "core/vec4.h"
#include "fx/fxtypes.h"
#include "audio/sfxplayer.h"
#include "gamemodes/offlinemodes.h"
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#include "score/boostbar.h"
#include "camera/cameratuning.h"
#include "world/eventdata.h"
#include "vehicle/vehiclesim.h"     // CVehicle::SetForwardSpeed 0x1204C0, ActivateCrashBreaker 0x119C90
#include "ai/aiplanner.h"           // CAIPlanner::Reset 0x179760
#include "traffic/trafficcar.h"     // g_nearTraffic 0x649A8E, g_numNearTraffic 0x649B3C, g_trafficDrivers 0x625FB0
#include "camera/tracktables.h"         // FindTrackIndex 0x158640, GetTrackRegion 0x1586A0
#include "world/trafficsystem.h"        // g_trafficSystem
#include "world/worldstream.h"          // CWorldStream::SectionOfB 0x19CEE0
#include "vehicle/carentity.h"
#include "vehicle/entitytable.h"
#include "vehicle/poolcar.h"

// The compiler's own copy of the header inline (score/combo.h), called where it is not inlined.
// FUNCTION: 0x00199350 ?Post@CScoreCombo@@
HEADER_INLINE(bool CScoreCombo::Post(int msg, int value, int mask, bool force))


extern int g_tailgatePoints[];                              // 0x3F74C0

extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost, g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam;
extern float g_takedownContactMin, g_doubleTakedownWindow, g_takedownSpreeWindow, g_doubleRevengeWindow, g_propHitChainTime;
extern int   g_perfectLapPoints, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
extern int   g_noMercyPoints, g_youWereLuckyPoints, g_takedownDeniedPoints, g_burnoutLapPoints, g_nearMissPoints, g_lapLeadPoints;
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[], g_takedownChainPoints[10];
extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost;   // 0x3F742C, 0x3F73F8, 0x3F73FC
extern float g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam, g_takedownContactMin;  // 0x3F7400, 0x3F7404, 0x3F7408, 0x3F740C
extern float g_doubleTakedownWindow, g_takedownSpreeWindow;    // 0x3F7410, 0x3F7414
extern float g_doubleRevengeWindow, g_propHitChainTime;                  // 0x3F7418, 0x3F741C (60.0, 2.0)
extern int   g_perfectLapPoints, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
                                                            // 0x3F7468, 0x3F746C, 0x3F7470, 0x3F7474, 0x3F7478
extern int   g_noMercyPoints;                                 // 0x4A1E2C
extern int   g_youWereLuckyPoints, g_takedownDeniedPoints, g_burnoutLapPoints, g_nearMissPoints, g_lapLeadPoints;
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[];  // 0x3F74CC, 0x3F74D8, 0x3F74E4, 0x3F74F4
extern int   g_takedownChainPoints[10];                      // 0x3F7508

extern float g_maxCrashWaitTime;             // 0x003F7404 (1.0)
extern int   g_youWereLuckyPoints;             // 0x003F7488 (15)
extern int   g_takedownDeniedPoints;             // 0x003F748C (10)

// The rules of the session's game mode, read from g_session rather than g_game.current (the same variable).
#define SESSION_MODE() (g_session->mode)
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70 the traffic models' ids

extern int g_positionPoints[];                  // 0x003F74F4
extern float g_boostStartBoost;                      // 0x003F73F8 (50.0)

extern float g_carClearWaitTime;                  // 0x003F7400 (1.0)
extern int   g_grindPoints[];                   // 0x003F74D8
void __stdcall ScoreComboStep(CScoreCombo *combo, int kind, CRacer *victim, int value, int event);   // 0x0019A050 (below)

extern float g_tradeBoost;                     // 0x003F742C (3.0)
// g_nearMissChainTime (0x003F73D0, 5.0): near miss: streak ends this long after the last one (s)
extern int   g_nearMissPoints;        // 0x003F7480 (20) near miss: points per streak count
extern int   g_nearMissAwards[];      // 0x003F74E4 (5, 10, 15, 25) near-miss streak award points by level
extern float g_maxCrashWaitTimeNoSlam;             // 0x003F7408 (0.5) how long the contact timer is kept after the contact (s)
extern int   g_rubbingAwards[];           // 0x003F74CC (5, 10, 15) rubbing points by grade

extern int   g_perfectLapPoints;         // 0x003F7468 (500)
extern int   g_burnoutLapPoints;         // 0x003F747C (1000)
extern int   g_lapLeadPoints;           // 0x003F7484 (250) leading at the end of a lap (message 0x76)

// The combo tables ScoreComboStep reads: messages (EAward) here, points in score.cpp. Two entries per kind of repeat
// (EComboKind), the first for one repeat and the second for more; COMBOKIND_NONE and FIRST are no repeats and empty. The second table
// is for a combo that began with a slam and has only slams.
extern const unsigned char g_comboRepeatMsg[10] = { 0, 0, 0, 0, 101, 102, 102, 102, 103, 104 }; // 0x003A4AEC
extern const unsigned char g_comboRepeatMsgSlam[10] = { 0, 0, 0, 0, 105, 107, 109, 110, 111, 112 }; // 0x003A4AF8
extern int g_comboRepeatPoints[];                   // 0x003F75DC
extern int g_comboRepeatPointsSlam[];               // 0x003F7604
#define COMBO_REPEAT(level, kind) ((level) + (kind) * 2 - 5)     // level 1-2, kind 2-4: entry 0-5 behind the four empty ones
// The message of a contact by EComboStep and level: three each of rubbing, grinding and tailgating (kind 2, ScoreTailgateAward);
// trading paint and a nudge have one.
extern const unsigned char g_comboEventMsg[15] = { 55, 56, 57, 58, 59, 60, 61, 62, 63, 68, 68, 68, 64, 64, 64 }; // 0x003A4B04 (event + kind * 3, kind 0-4)
// The message of a slam by CarsMeeting's kind (slam, shunt, sideswipe, T-bone), four each: plain, EXTREME (a weak victim), BOOST
// (the attacker boosts), both. ScoreComboStep skips the first four of the attacker's.
extern const unsigned char g_slamMsgOwn[20] = {          // 0x003A4B14
    0, 0, 0, 0,
    69, 70, 71, 72, 85, 86, 87, 88, 93, 94, 95, 96, 77, 78, 79, 80,
};
extern const unsigned char g_slamMsgVictim[16] = {       // 0x003A4B28
    73, 74, 75, 76, 89, 90, 91, 92, 97, 98, 99, 100, 81, 82, 83, 84,
};

// Post the message on a combo and, in a scoring mode, add the points to its racer's totals. `racer` must be a reference.
static __forceinline void PostAndPay(CScoreCombo *combo, CRacer *const &racer, int msg, int value)
{
    combo->Post(msg, value, 1, false);
    CRaceProgress *stats = &racer->progress;
    if (SESSION_MODE()->GetScoreModeFlags() & 1) {
        int n = (int)(float)value;
        ProgressTotalPoints(stats) += n;
        ProgressAttackPoints(stats) += n;
    }
}

extern float g_takedownContactMin;      // 0x003F740C (0.5): contact time with a rival that counts for a takedown

extern int   g_takedownPoints;          // 0x003F746C (1000) a takedown
extern int   g_revengePoints;           // 0x003F7470 (350) the revenge bonus
extern int   g_psycheOutPoints;        // 0x003F7474 (150) a Psyche Out (message 0xA9)
extern int   g_aftertouchTakedownPoints;      // 0x003F7478 (250) an aftertouch takedown (messages in g_aftertouchMessages)
extern float g_doubleTakedownWindow;    // 0x003F7410 (1.0) s between takedowns for a double takedown
extern float g_takedownSpreeWindow;    // 0x003F7414 (30.0) s for a takedown spree
extern int   g_takedownChainPoints[10];  // 0x003F7508 [0..3] double takedown, [4..7] spree, [8..9] double revenge
// The messages of the first to the fifth aftertouch takedown of one crash (AWARD_AFTERTOUCH_TAKEDOWN on), not of slams.
extern const unsigned char g_aftertouchMessages[5] = { 170, 171, 172, 173, 174 }; // 0x003A4B38
// { message, points, variants } of the scoring events (declared in score/combo.h).
extern const SScoreEventInfo g_scoreEvents[30] = {       // 0x003A4B40
    { 1, 25, 0, 0 }, { 2, 25, 0, 0 }, { 3, 25, 0, 0 }, { 4, 40, 0, 0 }, { 5, 50, 2, 0 }, { 7, 50, 0, 0 },
    { 8, 50, 4, 0 }, { 12, 50, 0, 0 }, { 13, 50, 0, 0 }, { 14, 50, 0, 0 }, { 15, 50, 0, 0 }, { 16, 50, 0, 0 },
    { 17, 50, 0, 0 }, { 18, 50, 2, 0 }, { 20, 50, 0, 0 }, { 21, 50, 0, 0 }, { 22, 50, 0, 0 }, { 23, 50, 3, 0 },
    { 26, 40, 2, 0 }, { 28, 40, 0, 0 }, { 29, 40, 0, 0 }, { 30, 25, 0, 0 }, { 31, 25, 0, 0 }, { 32, 25, 0, 0 },
    { 33, 25, 0, 0 }, { 34, 25, 0, 0 }, { 35, 50, 0, 0 }, { 36, 50, 0, 0 }, { 37, 50, 2, 0 }, { 128, 0, 0, 0 },
};
const float krZoneWhole = 1.0f;                          // 0x003A4BB8, reader not known
inline float UnplacedConstants496b(float r) { return r * krZoneWhole; }

// A signature-takedown zone: a range of a track's sections where a takedown into a marked wall is a signature takedown (67
// entries). Section 20 of the track before the last two is in no range: there it is a plain wall takedown.
struct STakedownZone
{
    CgsID         track;                // +0x00 the track id (compared with g_raceState.trackIdLo/Hi)
    unsigned char msg;                  // +0x08 AWARD_SIGNATURE_FIRST + its number
    unsigned char sectionMin;           // +0x09
    unsigned char sectionMax;           // +0x0A
    unsigned char pad[5];
};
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
// A signature takedown on a traffic model in a region (8 entries).
struct STakedownCar
{
    int region;                         // +0x00 GetTrackRegion
    int variant;                        // +0x04 the load it must carry (CB3TrafficVehicle::m_payload), < 0 = any
    CgsID model;                        // +0x08 the traffic model's id (of a big rig that of its trailer)
    int msg;                            // +0x10 AWARD_SIGNATURE_FIRST + its number
    int pad;
};
extern const STakedownCar g_takedownCars[8] = {          // 0x003A4FF0
    { 0, -1, 0xBEE0FDB3A1396000ui64, 179, 0 }, { 0, 2, 0x77042838671C1400ui64, 180, 0 },
    { 0, -1, 0x7704283867403600ui64, 176, 0 }, { 1, -1, 0xBEE0FDB3A1396000ui64, 181, 0 },
    { 1, -1, 0x77042838673E4200ui64, 182, 0 }, { 1, -1, 0x7704283867413000ui64, 188, 0 },
    { 2, -1, 0x5B55839B95F5FE00ui64, 190, 0 }, { 2, -1, 0x7704283867163800ui64, 194, 0 },
};

// CScoreCombo::Post with mask 3 (events or takedowns count), expanded in place for the revenge award of Credit.
static __forceinline void PostHere(CScoreCombo *combo, int msg, int points, bool force)
{
    if (g_game.IsCrashMode())
        return;
    if (combo->m_award > msg) {
        if (g_game.current->mode->GetScoreModeFlags() & 3)
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_forced = force;
        if (!combo->m_racer->progress.crashing || force) {
            if (!(g_game.current->mode->GetScoreModeFlags() & 3))
                points = 0;
            combo->m_award = msg;
            combo->m_awardValue = Max(points, combo->m_awardValue);
            combo->m_awardTime = combo->m_racer->progress.time;
            combo->m_showAward = true;
        }
    }
}
extern const unsigned char g_aftertouchMessages[5];
extern const STakedownZone g_takedownZones[67];
extern const STakedownCar g_takedownCars[8];
extern float g_boostStartBoost;
extern float g_takedownBoost;
extern float g_carClearWaitTime;
extern float g_maxCrashWaitTime;
extern float g_maxCrashWaitTimeNoSlam;
extern float g_takedownContactMin;
extern float g_doubleTakedownWindow;
extern float g_takedownSpreeWindow;
extern float g_doubleRevengeWindow;
extern float g_propHitChainTime;
extern float g_tradeBoost;
extern int g_perfectLapPoints;
extern int g_takedownPoints;
extern int g_revengePoints;
extern int g_psycheOutPoints;
extern int g_aftertouchTakedownPoints;
extern int g_burnoutLapPoints;
extern int g_nearMissPoints;
extern int g_lapLeadPoints;
extern int g_youWereLuckyPoints;
extern int g_takedownDeniedPoints;
extern int g_tailgatePoints[3];
extern int g_rubbingAwards[3];
extern int g_grindPoints[3];
extern int g_nearMissAwards[4];
extern int g_positionPoints[5];
extern int g_comboRepeatPoints[10];
extern int g_comboRepeatPointsSlam[10];
extern int g_noMercyPoints;

// Posts the tailgating award for the level that the tracker (a CThresholdTracker) has reached and pays its points.
// FUNCTION: 0x00199460
void ScoreTailgateAward(CScoreCombo *combo, void *tracker)
{
    int step = ((CThresholdTracker *)tracker)->level;
    if (step == -1)
        return;
    int points = g_tailgatePoints[step];
    combo->Post(g_comboEventMsg[2 * 3 + step], points, 1, false);       // 0x003A4B0A = the entries of kind 2
    CRaceProgress *progress = &combo->m_racer->progress;
    if (g_game.current->mode->GetScoreModeFlags() & 1) {
        int n = (int)(float)points;
        ProgressTotalPoints(progress) += n;
        progress->attackPoints += n;
    }
}

// FUNCTION: 0x001994d0
// Credits `combo`'s racer with a takedown of `victim`: picks the message (the plain one, into traffic by its type,
// into a wall (m_hitWall), a signature zone or car from the tables, Psyche Out, or aftertouch), posts it with the
// points, counts the kind (aftertouch, signature or standard: the TAKEDOWN BREAKDOWN rows),
// pays the double takedown, the spree and the revenge bonus, and adds the points to the racer's totals. `this` is what made the
// victim crash, and is 0 when it is no longer crashing (ScoreTakedown): then there is no cause to name.
// A sixth takedown within the short time takes the next table's first entries: 300 points and the message REVENGE!.
// Must stay: m_hitter read again for `driver`, and the tables indexed at each use.
void CAwardTracker::Credit(CScoreCombo *combo, CRacer *victim, unsigned char psycheOut, unsigned char aftertouch)
{
    float now = combo->m_racer->progress.time;
    bool single = g_raceState.numLocal == 1;
    if (this) {
        combo->m_hitWall = m_hitWall;
        combo->m_hitter = m_hitter;
    } else {
        combo->m_hitWall = false;
        combo->m_hitter = 0;
    }
    *(unsigned char *)&combo->m_psycheOut = psycheOut;
    *(unsigned char *)&combo->m_aftertouch = aftertouch;
    combo->m_revenge = combo->m_racer->progress.revengeDue[victim->progress.slot];
    combo->m_takedownTimes[victim->progress.slot] = now;
    int msg = AWARD_TAKEDOWN;
    int points = g_takedownPoints;
    if (combo->m_aftertouch) {          // an aftertouch takedown: no signature, no chain, no revenge
        msg = g_aftertouchMessages[Min(combo->m_numAftertouch, 4)];
        combo->m_numAftertouch++;
        combo->m_racer->progress.numAftertouch++;
        points = g_aftertouchTakedownPoints;
        combo->Post(msg, points, 3, true);
    } else {
        // Signature takedowns (1500 points): at certain places of a track, or into certain cars of the traffic. One player only.
        bool special = false;
        if (this) {
            if (m_hitWall) {
                msg = AWARD_WALL_TAKEDOWN;
                if (single && victim->progress.m4FC == 1) {
                    for (int i = 0; i < 67; i++) {
                        if (*(const CgsID *)&g_raceState.trackIdLo != g_takedownZones[i].track)
                            continue;
                        CCarEntity *car = (CCarEntity *)g_slotCars[victim->progress.slot].car;
                        int slot = car->m_streamSection;
                        if (slot < 0)
                            continue;
                        int section = g_worldStreams[car->m_streamIndex].SectionOfB(slot);
                        if (section >= g_takedownZones[i].sectionMin && section <= g_takedownZones[i].sectionMax) {
                            msg = g_takedownZones[i].msg;
                            points = 1500;
                            special = true;
                            break;
                        }
                    }
                }
            } else if (m_byTraffic) {
                switch (((CB3TrafficVehicle *)m_hitter)->m_type) {
                case TRAFFICTYPE_CAR: msg = AWARD_CAR_TAKEDOWN; break;
                case TRAFFICTYPE_VAN: msg = AWARD_VAN_TAKEDOWN; break;
                case TRAFFICTYPE_TRUCK: msg = AWARD_TRUCK_TAKEDOWN; break;
                case TRAFFICTYPE_BIG_RIG: msg = AWARD_BIG_RIG_TAKEDOWN; break;
                case TRAFFICTYPE_BUS: msg = AWARD_BUS_TAKEDOWN; break;
                case TRAFFICTYPE_L_TRAIN: msg = AWARD_L_TRAIN_TAKEDOWN; break;
                case TRAFFICTYPE_TRAM: msg = AWARD_TRAM_TAKEDOWN; break;
                case TRAFFICTYPE_MONORAIL: msg = AWARD_MONORAIL_TAKEDOWN; break;
                case TRAFFICTYPE_TRAILER: msg = AWARD_TRAILER_TAKEDOWN; break;
                }
                if (single) {
                    CB3TrafficVehicle *driver = (CB3TrafficVehicle *)m_hitter;
                    if (driver->m_type == TRAFFICTYPE_BIG_RIG) {        // its trailer decides, if it still has one
                        CPoolCar *car = (CPoolCar *)((CEntitySlot *)driver->m_entitySlot)->obj;
                        CPoolCar *towed = car->m_towPartner;
                        if (towed)
                            driver = &g_trafficDrivers[towed->m_driver];
                    }
                    CgsID model = g_trafficCarIds[driver->m_modelIndex];
                    int track = FindTrackIndex(*(CgsID *)&g_raceState.trackIdLo);
                    if (track != -1) {
                        for (int i = 0; i < 8; i++) {
                            if (GetTrackRegion(track) != g_takedownCars[i].region || model != g_takedownCars[i].model)
                                continue;
                            if (g_takedownCars[i].variant >= 0) {
                                if ((char)driver->m_payload == (char)g_takedownCars[i].variant) {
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
        if (combo->m_psycheOut && !special) {
            msg = AWARD_PSYCHE_OUT;
            points = g_psycheOutPoints;
        }
        combo->Post(msg, points, 3, combo->m_forced);
        combo->m_signature = -1;
        if (special) {
            if (msg >= AWARD_SIGNATURE_FIRST && msg <= AWARD_SIGNATURE_LAST) {
                int signature = msg - AWARD_SIGNATURE_FIRST;
                combo->m_signature = signature;
                combo->m_racer->progress.signatureTakedowns |= 1u << signature;
            }
            combo->m_racer->progress.numSignature++;
        } else {
            combo->m_racer->progress.numStandard++;
        }
        // More takedowns within the short time (double takedown ...) and within the long one (spree) add points.
        float &quick = combo->m_doubleEnd;
        if (quick > now || quick == -1.0f) {
            int n = ++combo->m_doubleCount;
            quick = g_doubleTakedownWindow + now;
            if (n > 1) {
                int k = Min(n - 2, 4);
                points += g_takedownChainPoints[k];
                combo->Post(k + AWARD_DOUBLE_TAKEDOWN, points, 3, combo->m_forced);
            }
        }
        float &chain = combo->m_spreeEnd;
        if (chain > now || chain == -1.0f) {
            int n = ++combo->m_spreeCount;
            chain = g_takedownSpreeWindow + now;
            if (n > 1) {
                int k = Min(n - 1, 4) - 1;
                points += g_takedownChainPoints[4 + k];
                combo->Post(k + AWARD_TAKEDOWNS_IN_A_ROW, points, 3, combo->m_forced);
            }
        }
        if (combo->m_revenge) {
            points += g_revengePoints;
            PostHere(combo, AWARD_REVENGE, points, combo->m_forced);
        }
    }
    CRaceProgress *p = &combo->m_racer->progress;
    if (g_game.current->mode->GetScoreModeFlags() & 3) {
        int v = (int)(float)points;
        int *takedownTotal = &p->takedownPoints;
        p->points += v;
        *takedownTotal += v;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00199ab0
// Pays and posts the crash-escape award for the wreck in slot `idx`: the message and the points by the nearest distance in metres;
// if the wreck flew over the racer, the message names what flew instead (the points stay). The distance noted is always less than 8
// (g_crashEscapeRadius, DetectCrashNearMiss), so the plain CRASH ESCAPE! with its 25 points never comes.
void ScoreCrashEscapeAward(CScoreCombo *combo, int idx)
{
    CRacer *racer = combo->m_racer;
    int msg = AWARD_CRASH_ESCAPE;
    int pts = 0x19;
    if (racer->progress.crashEscapeDistance[idx] <= 15.0f) {
        if (racer->progress.crashEscapeDistance[idx] <= 5.0f) {
            msg = AWARD_EXTREME_ESCAPE;
            pts = 0x64;
        } else {
            msg = AWARD_JUST_ESCAPED;
            pts = 0x32;
        }
    }
    if (racer->progress.crashEscapeHeight[idx] != -1.0f) {
        switch (racer->progress.crashEscapeKind[idx]) {
        case TRAFFICTYPE_CAR: msg = AWARD_UNDER_CAR; break;
        case TRAFFICTYPE_VAN: msg = AWARD_UNDER_VAN; break;
        case TRAFFICTYPE_TRUCK: msg = AWARD_UNDER_TRUCK; break;
        case TRAFFICTYPE_BIG_RIG: msg = AWARD_UNDER_RIG; break;
        case TRAFFICTYPE_BUS: msg = AWARD_UNDER_BUS; break;
        case TRAFFICTYPE_L_TRAIN: msg = AWARD_UNDER_L_TRAIN; break;
        case TRAFFICTYPE_TRAM: msg = AWARD_UNDER_TRAM; break;
        case TRAFFICTYPE_MONORAIL: msg = AWARD_UNDER_MONORAIL; break;
        case TRAFFICTYPE_TRAILER: msg = AWARD_UNDER_TRAILER; break;
        case ESCAPEKIND_RACER: msg = AWARD_UNDER_RIVAL; break;
        }
    }
    if (SESSION_MODE()->GetScoreModeFlags() & 1) {
        int n = (int)(float)pts;
        int *pa = &racer->progress.points;
        *pa += n;
        int *pb = &racer->progress.attackPoints;
        *pb += n;
    }
    combo->Post(msg, pts, 1, false);
}
#pragma inline_depth()

// FUNCTION: 0x00199be0
// Posts the award "Takedown Denied".
void PostTakedownDenied(CScoreCombo *combo)
{
    combo->Post(AWARD_TAKEDOWN_DENIED, g_takedownDeniedPoints, 1, false);
}

// FUNCTION: 0x00199ca0
// Posts the award LUCKY ESCAPE! (the tuning calls it "Denied (You Were Lucky)").
void PostLuckyEscape(CScoreCombo *combo)
{
    combo->Post(AWARD_LUCKY_ESCAPE, g_youWereLuckyPoints, 1, false);
}
// FUNCTION: 0x00199d60
// Posts the award BOOST LOCKED! One caller (0x29E68, game-mode rules).
void CScoreCombo::PostBoostLocked()
{
    Post(AWARD_BOOST_LOCKED, 0, -1, false);
}

// FUNCTION: 0x00199e10
// Shows the message of a scoring event, one of the stunts of a crash (CRASHNAME_, chosen in fx/crashrecorder.cpp), cycling through
// its variants, and, when the mode scores events, adds its points to the racer.
void CScoreCombo::ScoreEvent(int event)
{
    if (event == SCOREEVENT_NONE)
        return;
    int variants = g_scoreEvents[event].variants;
    int points = g_scoreEvents[event].points;
    int msg = g_scoreEvents[event].message;
    if (variants) {
        msg += m_variant++ % variants;
        if (m_variant > 1000)
            m_variant = 0;
    }
    Post(msg, points, 1, false);
    CRaceProgress *progress = &m_racer->progress;
    if (g_game.current->mode->GetScoreModeFlags() & 1) {
        int n = (int)(float)points;
        ProgressTotalPoints(progress) += n;
        ProgressEventPoints(progress) += n;
    }
}

// FUNCTION: 0x00199eb0
// Award 0xC5 + type (an EMedal: GOT BRONZE / SILVER / GOLD MEDAL!) with a value. One caller (0x25E4B, Road Rage).
void CScoreCombo::PostAward(int type, int value)
{
    switch (type) {
    case MEDAL_BRONZE:
        Post(AWARD_BRONZE_MEDAL, value, 3, false);
        break;
    case MEDAL_SILVER:
        Post(AWARD_SILVER_MEDAL, value, 3, false);
        break;
    case MEDAL_GOLD:
        Post(AWARD_GOLD_MEDAL, value, 3, false);
        break;
    }
}

// FUNCTION: 0x0019a030
// The last racer hit (a CRacer *, not an event) while a combo runs, else 0. The tags over the cars ask it (vehicle/cartags.cpp).
int CScoreCombo::ComboVictim() const
{
    if (m_kind > 0)
        return (int)m_lastVictim;
    return 0;
}

// FUNCTION: 0x0019a050
// One contact of the combo's racer with a rival, `victim`: `kind` is an EComboStep, `value` its points, `event` the level reached
// by rubbing or grinding (else 0; a slam's -1 is not used).
// While a combo runs (it ends 8 s after the last contact, ScoreComboUpdate), another contact more than a second after the count
// last changed is a repeat (EComboKind: the same victim, one that has hit us since, or another). It posts the repeat's
// message and pays its points on top of `value`, to the victim too for COMBOKIND_HIT_BACK. Trading paint or a nudge with another
// victim begins a new combo instead.
// Without a repeat it is the message of the contact itself: slams from the slam tables (own and victim), others from the
// event table, where NUDGE! becomes BOOST NUDGE! while the attacker boosts and the victim has its own. The victim gets the points
// too, except for a slam or a nudge. Records the victim and the time on both. The repeated stores and table indices must stay.
void __stdcall ScoreComboStep(CScoreCombo *combo, int kind, CRacer *victim, int value, int event)
{
    CRacer *racer = combo->m_racer;
    float now = racer->progress.time;
    bool reset = false;
    if (combo->m_lastVictim != victim && (kind == COMBOSTEP_TRADE_PAINT || kind == COMBOSTEP_NUDGE))
        reset = true;
    unsigned msg, msg2;
    if (combo->m_kind == COMBOKIND_NONE || reset) {
        combo->m_kind = COMBOKIND_FIRST;
        combo->m_count = 0;
        combo->m_slamCombo = kind == COMBOSTEP_SLAM;
        combo->m_lastTime = racer->progress.time;
    } else {
        if (kind != COMBOSTEP_SLAM)
            combo->m_slamCombo = reset;
        const float &last = combo->m_lastTime;      // ONLY-MATCHING: a reference, so that the sum below loads it first
        int repeatKind;                             // the m_kind of this contact, if it counts as a repeat
        if (combo->m_lastVictim == victim)
            repeatKind = (combo->m_hitBy == victim && combo->m_hitByTime > combo->m_stepTime) ? COMBOKIND_HIT_BACK : COMBOKIND_SAME_VICTIM;
        else
            repeatKind = COMBOKIND_OTHER_VICTIM;
        if (racer->progress.time > last + kUnity) {
            if (combo->m_kind == repeatKind) {
                combo->m_count += 1;
                combo->m_lastTime = racer->progress.time;
            } else {
                combo->m_kind = repeatKind;
                combo->m_count = 1;
                combo->m_lastTime = racer->progress.time;
            }
            int level = Min(combo->m_count, 2);
            int bonus;
            if (combo->m_slamCombo) {
                msg = g_comboRepeatMsgSlam[COMBO_REPEAT(level, combo->m_kind) + 4];
                bonus = g_comboRepeatPointsSlam[COMBO_REPEAT(level, combo->m_kind) + 4];
            } else {
                msg = g_comboRepeatMsg[COMBO_REPEAT(level, combo->m_kind) + 4];
                bonus = g_comboRepeatPoints[COMBO_REPEAT(level, combo->m_kind) + 4];
            }
            if (msg)
                PostAndPay(combo, combo->m_racer, msg, value + bonus);
            if (repeatKind == COMBOKIND_HIT_BACK)
                PostAndPay(&victim->progress.combo, victim, msg, bonus + value);
            if (msg)
                goto done;
        }
    }
    bool victimPoints = false;
    if (kind == COMBOSTEP_SLAM) {
        int i = 0;
        if (combo->m_slamWeakVictim)
            i = 1;
        if (combo->m_slamBoosting)
            i += 2;
        i += combo->m_slamKind * 4;
        msg2 = g_slamMsgVictim[i];
        msg = g_slamMsgOwn[i + 4];
    } else {
        msg = g_comboEventMsg[event + kind * 3];
        if (msg == AWARD_NUDGE) {
            if (combo->m_racer->progress.boostBar.m_boosting) {
                msg = AWARD_BOOST_NUDGE;
                msg2 = AWARD_BOOST_NUDGED;
            } else {
                msg2 = AWARD_NUDGED;
            }
        } else {
            msg2 = msg;
            victimPoints = true;
        }
    }
    if (msg)
        PostAndPay(combo, combo->m_racer, msg, value);
    if (msg2)
        PostAndPay(&victim->progress.combo, victim, msg2, victimPoints ? value : 0);
done:
    combo->m_stepKind = kind;
    combo->m_stepTime = now;
    combo->m_lastVictim = victim;
    victim->progress.combo.m_hitBy = combo->m_racer;
    victim->progress.combo.m_hitByTime = combo->m_racer->progress.time;
}
