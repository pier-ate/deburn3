// Score combo: the award messages of a racer (takedowns, crash escapes, tailgating, scoring events, combos of slams and
// Trading Paint) and the points that go with them. The object is the per-racer score combo at CRacer+0x11F4 (include/score/combo.h).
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
#include "game/raceobj.h"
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
#include "core/conv.h"
#include "core/valuedb.h"
#include "ai/aibehaviour.h"
#include "vehicle/raceresults.h"
#include <float.h>
#include "debug/entitymgr.h"
#include "core/vec4.h"
#include "fx/fxtypes.h"
#include "audio/sfxplayer.h"
#include "gamemodes/offlinemodes.h"
#include "ai/aituning.h"            // g_aiRandom 0x47A138
#include "score/boostbar.h"
#include "camera/cameratuning.h"
#include "world/worldenv.h"
#include "vehicle/vehiclesim.h"     // CVehicle::SetForwardSpeed 0x1204C0, ActivateCrashBreaker 0x119C90
#include "ai/aiplanner.h"           // CAIPlanner::Reset 0x179760
#include "traffic/trafficcar.h"     // g_nearTraffic 0x649A8E, g_numNearTraffic 0x649B3C, g_trafficDrivers 0x625FB0
#include "camera/tracktables.h"         // FindTrackIndex 0x158640, GetTrackRegion 0x1586A0
#include "world/trafficnet.h"           // g_trafficWorld 0x6137E0
#include "world/worldstream.h"          // CWorldStream::SectionOfB 0x19CEE0

// The compiler's own copy of the header inline (score/combo.h), called where it is not inlined.
// FUNCTION: 0x00199350 ?Post@CScoreCombo@@
HEADER_INLINE(bool CScoreCombo::Post(int msg, int value, int mask, bool force))


extern int g_tailgatePoints[];                              // 0x3F74C0

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }
extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost, g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam;
extern float g_takedownContactMin, g_takedownChainWindowA, g_takedownChainWindowB, g_doubleRevengeWindow, g_propHitChainTime;
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
extern int   g_noMercyPoints, g_youWereLuckyPoints, g_takedownDeniedPoints, g_lapAwardPointsB, g_nearMissPoints, g_lapLeadPoints;
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[], g_takedownChainPoints[10];
extern float g_tradeBoost, g_boostStartBoost, g_takedownBoost;   // 0x3F742C, 0x3F73F8, 0x3F73FC
extern float g_carClearWaitTime, g_maxCrashWaitTime, g_maxCrashWaitTimeNoSlam, g_takedownContactMin;  // 0x3F7400, 0x3F7404, 0x3F7408, 0x3F740C
extern float g_takedownChainWindowA, g_takedownChainWindowB;    // 0x3F7410, 0x3F7414
extern float g_doubleRevengeWindow, g_propHitChainTime;                  // 0x3F7418, 0x3F741C (60.0, 2.0)
extern int   g_lapAwardPointsA, g_takedownPoints, g_revengePoints, g_psycheOutPoints, g_aftertouchTakedownPoints;
                                                            // 0x3F7468, 0x3F746C, 0x3F7470, 0x3F7474, 0x3F7478
extern int   g_noMercyPoints;                                 // 0x4A1E2C
extern int   g_youWereLuckyPoints, g_takedownDeniedPoints, g_lapAwardPointsB, g_nearMissPoints, g_lapLeadPoints;
extern int   g_rubbingAwards[], g_grindPoints[], g_nearMissAwards[], g_positionPoints[];  // 0x3F74CC, 0x3F74D8, 0x3F74E4, 0x3F74F4
extern int   g_takedownChainPoints[10];                      // 0x3F7508

extern float g_maxCrashWaitTime;             // 0x003F7404 (1.0)
extern int   g_youWereLuckyPoints;             // 0x003F7488 (15)
extern int   g_takedownDeniedPoints;             // 0x003F748C (10)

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

extern int g_positionPoints[];                  // 0x003F74F4
extern float g_boostStartBoost;                      // 0x003F73F8 (50.0)

// The per-racer award tracker at racer+0x13D8: the last hit on this racer. Credit (0x1994D0) reads it for the takedown kind.
struct CAwardTracker
{
    bool  m_byRacer;                    // +0x00 the hit came from a racer (signature takedown zones)
    bool  m_byTraffic;                  // +0x01 the hit came from a traffic car (m_08 = its driver record)
    char  m_pad02[0x08 - 0x02];
    char *m_08;                         // +0x08 the hitter (CB3TrafficVehicle record when m_byTraffic)

    void Credit(CScoreCombo *combo, CRacer *racer, unsigned char flagA, unsigned char flagB);
};

extern float g_carClearWaitTime;                  // 0x003F7400 (1.0)
extern int   g_grindPoints[];                   // 0x003F74D8
void __stdcall ScoreComboStep(CScoreCombo *combo, int a, CRacer *victim, int value, int event);   // 0x0019A050 (below)

extern float g_tradeBoost;                     // 0x003F742C (3.0)
// g_nearMissChainTime (0x003F73D0, 5.0): near miss: streak ends this long after the last one (s)
extern int   g_nearMissPoints;        // 0x003F7480 (20) near miss: points per streak count
extern int   g_nearMissAwards[];      // 0x003F74E4 (5, 10, 15, 25) near-miss streak award points by level
extern float g_maxCrashWaitTimeNoSlam;             // 0x003F7408 (0.5) how long the contact timer is kept after the contact (s)
extern int   g_rubbingAwards[];           // 0x003F74CC (5, 10, 15) rubbing points by grade

extern int   g_lapAwardPointsA;         // 0x003F7468 (500)
extern int   g_lapAwardPointsB;         // 0x003F747C (1000)
extern int   g_lapLeadPoints;           // 0x003F7484 (250) leading at the end of a lap (message 0x76)

// The combo tables ScoreComboStep reads: messages here, points in score.cpp. Two entries per repeat kind (see there), the
// first for one repeat and the second for more; kinds 0 and 1 are empty.
extern const unsigned char g_comboRepeatMsg[10] = { 0, 0, 0, 0, 101, 102, 102, 102, 103, 104 }; // 0x003A4AEC
extern const unsigned char g_comboRepeatMsgSlam[10] = { 0, 0, 0, 0, 105, 107, 109, 110, 111, 112 }; // 0x003A4AF8
extern int g_comboRepeatPoints[];                   // 0x003F75DC (20/30)
extern int g_comboRepeatPointsSlam[];               // 0x003F7604 (40/50/30)
#define COMBO_REPEAT(level, kind) ((level) + (kind) * 2 - 5)     // level 1-2, kind 2-4: entry 0-5 behind the four empty ones
extern const unsigned char g_comboEventMsg[15] = { 55, 56, 57, 58, 59, 60, 61, 62, 63, 68, 68, 68, 64, 64, 64 }; // 0x003A4B04 (event + kind * 3, kind 0-4)
extern const unsigned char g_slamMsgOwn[20] = {          // 0x003A4B14, slam kind 0 is empty
    0, 0, 0, 0,
    69, 70, 71, 72, 85, 86, 87, 88, 93, 94, 95, 96, 77, 78, 79, 80,
};
extern const unsigned char g_slamMsgVictim[16] = {       // 0x003A4B28
    73, 74, 75, 76, 89, 90, 91, 92, 97, 98, 99, 100, 81, 82, 83, 84,
};

// Post the message on a combo and, in a scoring mode, add the points to its racer's totals. `racer` must be a reference.
static __forceinline void MvpComboAward(CScoreCombo *combo, CRacer *const &racer, int msg, int value)
{
    combo->Post(msg, value, 1, false);
    char *stats = (char *)racer + 0x10D0;
    if (RawAt<CB3StageLogic *>(g_session, 0x1B8)->GetScoreModeFlags() & 1) {
        int n = (int)(float)value;
        RawAt<int>(stats, 0x4C) += n;
        RawAt<int>(stats, 0xB0) += n;
    }
}

extern float g_takedownContactMin;      // 0x003F740C (0.5): contact time with a rival that counts for a takedown

extern int   g_takedownPoints;          // 0x003F746C (1000) a takedown
extern int   g_revengePoints;           // 0x003F7470 (350) the revenge bonus
extern int   g_psycheOutPoints;        // 0x003F7474 (150) a Psyche Out (message 0xA9)
extern int   g_aftertouchTakedownPoints;      // 0x003F7478 (250) an aftertouch takedown (flagB; message from g_slamMessages)
extern float g_takedownChainWindowA;    // 0x003F7410 (1.0) s between takedowns for the quick chain
extern float g_takedownChainWindowB;    // 0x003F7414 (30.0) s for the long chain
extern int   g_takedownChainPoints[10];  // 0x003F7508 quick chain [0..], long chain [3..] (the game indexes up to 4)
extern const unsigned char g_slamMessages[5] = { 170, 171, 172, 173, 174 }; // 0x003A4B38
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

// A signature-takedown zone: a track section range where a racer takedown gets its own message (67 entries).
struct STakedownZone
{
    CgsID         track;                // +0x00 the track id (compared with g_raceState.f0c/f10)
    unsigned char msg;                  // +0x08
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
    int variant;                        // +0x04 the driver's +0x171, < 0 = any
    CgsID model;                        // +0x08 the traffic model's id
    int msg;                            // +0x10
    int pad;
};
extern const STakedownCar g_takedownCars[8] = {          // 0x003A4FF0
    { 0, -1, 0xBEE0FDB3A1396000ui64, 179, 0 }, { 0, 2, 0x77042838671C1400ui64, 180, 0 },
    { 0, -1, 0x7704283867403600ui64, 176, 0 }, { 1, -1, 0xBEE0FDB3A1396000ui64, 181, 0 },
    { 1, -1, 0x77042838673E4200ui64, 182, 0 }, { 1, -1, 0x7704283867413000ui64, 188, 0 },
    { 2, -1, 0x5B55839B95F5FE00ui64, 190, 0 }, { 2, -1, 0x7704283867163800ui64, 194, 0 },
};

#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))     // must be a macro, not RawAt

// CScoreCombo::Post for kind 3, expanded in place (the revenge award of Credit): keeps the highest message while it
// shows, and pays no points in a mode that does not count them.
static __forceinline void PostHere(CScoreCombo *combo, int msg, int points, bool force)
{
    if (g_game.IsCrashMode())
        return;
    if (combo->m_award > msg) {
        if (g_game.current->mode->GetScoreModeFlags() & 3)
            combo->m_awardValue = Max(points, combo->m_awardValue);
    } else {
        combo->m_11 = force;
        if (!RAWF(char, combo->m_racer, 0x18FA) || force) {    // RacerNoAwards
            if (!(g_game.current->mode->GetScoreModeFlags() & 3))
                points = 0;
            combo->m_award = msg;
            combo->m_awardValue = Max(points, combo->m_awardValue);
            combo->m_awardTime = RAWF(float, combo->m_racer, 0x10DC);
            combo->m_showAward = true;
        }
    }
}
extern const unsigned char g_slamMessages[5];
extern const STakedownZone g_takedownZones[67];
extern const STakedownCar g_takedownCars[8];
extern float g_boostStartBoost;
extern float g_takedownBoost;
extern float g_carClearWaitTime;
extern float g_maxCrashWaitTime;
extern float g_maxCrashWaitTimeNoSlam;
extern float g_takedownContactMin;
extern float g_takedownChainWindowA;
extern float g_takedownChainWindowB;
extern float g_doubleRevengeWindow;
extern float g_propHitChainTime;
extern float g_tradeBoost;
extern int g_lapAwardPointsA;
extern int g_takedownPoints;
extern int g_revengePoints;
extern int g_psycheOutPoints;
extern int g_aftertouchTakedownPoints;
extern int g_lapAwardPointsB;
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

// Posts the tailgating award for the tracker's current step and credits its points.
// FUNCTION: 0x00199460
void ScoreTailgateAward(CScoreCombo *combo, void *tracker)
{
    int step = RawAt<signed char>(tracker, 0x11);
    if (step == -1)
        return;
    int points = g_tailgatePoints[step];
    combo->Post(g_comboEventMsg[2 * 3 + step], points, 1, false);       // 0x003A4B0A = the entries of kind 2
    CRaceProgress *progress = &combo->m_racer->progress;
    if (g_game.current->mode->GetScoreModeFlags() & 1) {
        int n = (int)(float)points;
        ProgressPointsA(progress) += n;
        RawAt<int>(progress, 0xB0) += n;
    }
}

// FUNCTION: 0x001994d0
// Credits `combo`'s racer with a takedown of `victim`: picks the message (standard 0x93, the traffic kind 0x94..0x9C,
// a racer 0x9D, a signature zone/car from the tables, flagA = Psyche Out 0xA9, or flagB = aftertouch), posts it with the
// points, counts the kind (racer +0x118C aftertouch, +0x1190 signature, +0x1194 standard: the TAKEDOWN BREAKDOWN rows),
// pays the quick chain (double takedown), the long chain (spree) and the revenge bonus, and adds the points to the racer's
// totals (+0x4C, +0xAC). Must stay: m_08 read again for `driver`, and the tables indexed at each use.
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
        points = g_aftertouchTakedownPoints;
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
            points = g_psycheOutPoints;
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
    if (g_game.current->mode->GetScoreModeFlags() & 3) {
        int v = (int)(float)points;
        int *takedownTotal = &RAWF(int, p, 0xAC);
        RAWF(int, p, 0x4C) += v;
        *takedownTotal += v;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00199ab0
// Posts the crash-escape award for slot `idx`: the message and points by the
// nearest distance (+0x1570), or the message of its kind (+0x1540) if the wreck flew over the racer (+0x1558 is set).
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

// FUNCTION: 0x00199be0
// Posts award 0x35, "Takedown Denied".
void ScoreComboPostB(CScoreCombo *combo)
{
    combo->Post(0x35, g_takedownDeniedPoints, 1, false);
}

// FUNCTION: 0x00199ca0
// Posts award 0x36, "You Were Lucky".
void ScoreComboPostC(CScoreCombo *combo)
{
    combo->Post(0x36, g_youWereLuckyPoints, 1, false);
}
// FUNCTION: 0x00199d60
// Posts award 0xC3. One caller (0x29E68, game-mode rules).
void CScoreCombo::PostAwardC3()
{
    Post(0xC3, 0, -1, false);
}

// FUNCTION: 0x00199e10
// Shows the message of a scoring event (cycling through its variants) and, when the mode scores
// events, adds its points to the racer.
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
        ProgressPointsA(progress) += n;
        ProgressPointsB(progress) += n;
    }
}

// FUNCTION: 0x00199eb0
// Award 0xC5 + type (types 0..2) with a value. One caller (0x25E4B, game-mode rules).
void CScoreCombo::PostAward(int type, int value)
{
    switch (type) {
    case 0:
        Post(0xC5, value, 3, false);
        break;
    case 1:
        Post(0xC6, value, 3, false);
        break;
    case 2:
        Post(0xC7, value, 3, false);
        break;
    }
}

// FUNCTION: 0x0019a030
// The last scoring event while a combo is shown, else 0. Two callers (0x18F4F9, 0x18F53F).
int CScoreCombo::CurrentEvent() const
{
    if (m_kind > 0)
        return m_lastEvent;
    return 0;
}

// FUNCTION: 0x0019a050
// One scoring event on a racer's combo (kind: 0 rubbing, 1 grinding, 3 / 4 Trading Paint (4 = head-on), 5 slam; victim the
// other racer).
// A repeat on the same victim within a second of the last step grows the combo count (kind 2, or 3 when the
// victim's own combo targets us and is newer; 4 for another victim) and posts the repeat message and points on
// both sides. Otherwise the event's message: slams from the slam tables (own and victim), others from the event
// table, where 0x40 is head-on Trading Paint (0x41/0x43 with the bonus flag +0x11EE, else 0x40/0x42). Records the
// victim and the time on both. The repeated stores and table indices must stay.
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
                msg = g_comboRepeatMsgSlam[COMBO_REPEAT(level, RawAt<int>(c, 0xE4)) + 4];
                bonus = g_comboRepeatPointsSlam[COMBO_REPEAT(level, RawAt<int>(c, 0xE4)) + 4];
            } else {
                msg = g_comboRepeatMsg[COMBO_REPEAT(level, RawAt<int>(c, 0xE4)) + 4];
                bonus = g_comboRepeatPoints[COMBO_REPEAT(level, RawAt<int>(c, 0xE4)) + 4];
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
        msg = g_slamMsgOwn[i + 4];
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
