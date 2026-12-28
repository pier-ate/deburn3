// CB3AIDriver: steering angle and target speed of a computer driver (B3AIDriver.cpp on the PS2).
#define OWN_g_trackDataTables
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/movetime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

// The file's own constants, in the game's order; these come from a header of the driver.
const float krFullShare       = 1.0f;
const float krFullSteer       = 1.0f;
const float kAISteerRateUp    = 2.4f;                                   // 0x003A2AAC (the game reads the equal 0x003895AC)
const float kAISteerRateBack  = 8.1f;                                   // 0x003A2AB0
const float krBoostSpeedShare = 1.45f;                                  // 0x003A2AB4
const float krSteerSteps      = 8.0f;
const float krFullSpeed       = 1.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"

const float krMinTargetTime   = 1.0f;
const float krMaxTargetShift  = 4.0f;
const float krCatchUpShare    = 2.0f;
const float krSlowDownShare   = 2.0f;
const float krChaseSpeed      = 45.0f;                                  // 0x003A2AF8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants471(float r)
{
    return r * krFullShare + r * krFullSteer + r * krSteerSteps + r * krFullSpeed + r * krMinTargetTime + r * krCatchUpShare + r * krSlowDownShare;
}
#include "ai/airoad.h"
#include "ai/aiplanner.h"
#include "core/rdataconst.h"
#include "ai/aibehaviour.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include <string.h>
#include "game/racers.h"
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"
#include "world/eventdata.h"
#include "camera/cameratuning.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/aicar.h"
#include "audio/sound3d.h"
#include <math.h>

static __forceinline bool AIOwnerCarFlag(CAIOwner *o)
{
    return o->m_car && o->m_car->m_fullPhysics;
}

// What 0x172E80 reads of the driver's racer: the car's mode word (+0x1524) behind the car pointer (+0x2440).
struct CAISpeedCarView { char pad00[0x1524]; int m_mode; };
struct CAISpeedRacerView { char pad00[0x2440]; CAISpeedCarView *m_car; };
// The driver fields 0x172E80 reads: +0x213 flag, +0x7A0 racer, +0x9C0 steering angle, +0xA08 speed cap.
struct CAISpeedDriverView
{
    char    pad000[0x213];
    bool    m_drifting;
    char    pad214[0x7A0 - 0x214];
    CAISpeedRacerView *m_racer;
    char    pad7A4[0x9C0 - 0x7A4];
    float   m_steerAngle;
    char    pad9C4[0xA08 - 0x9C4];
    float   m_targetSpeed;
};

struct CAISpeedLapRacer { char pad00[0x10E4]; int m_lap; };
// The driver fields 0x172BC0 / 0x172D20 read.
struct CAITargetSpeedDriver
{
    char    pad000[0x7A0];
    CAISpeedLapRacer *m_racer;
    char    pad7A4[0xA04 - 0x7A4];
    float   m_timeError;
    char    padA08[0xA10 - 0xA08];
    signed char m_checkpoint;
};
// g_session's vtable: slot 6 (+0x18) is read by 0x172BC0 / 0x172D20.
struct CSnapSessionSlots
{
    virtual void Reset(); virtual void Start(); virtual void Update(); virtual void Render();
    virtual void Stop(); virtual void IsFinished(); virtual int GetLapCount();
};

// The 0x98-byte per-car record at g_trackDataTables[3] (+0x10/+0x50: two 16-entry blend weight tables).
struct CAIProfileRec
{
    char          pad00[0x10];
    float         m_wA[16];             // +0x10
    float         m_wB[16];             // +0x50
    unsigned char m_aggression, m_maxAggression, m_aggressionGain, m_catchupEnd, m_94;
    signed char   m_difficultyType;
    unsigned char m_flags, m_difficulty;
};
// The road speed entries from g_trackDataTables[0]+0x24 (16 bytes each).
struct CAIProfileEntry { float m_speed, m_a, m_b, m_c; };
// g_trackDataTables[0] header: +0x10 entry count, entries from +0x24.
struct CAIProfileRoad { char pad00[0x10]; unsigned m_count; char pad14[0x24 - 0x14]; CAIProfileEntry m_entries[1]; };
static __forceinline __m128 AIDriftCross(__m128 a, __m128 b)
{
    __m128 a1 = _mm_shuffle_ps(a, a, 0xC9);
    __m128 b1 = _mm_shuffle_ps(b, b, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    return _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
}

// What 0x171BE0 reads of the driver (+0x1F4 mode, +0x200 target point, +0x788 flag, +0x7A0 racer, +0x9C0
// steering angle) and of its car (+0x30 heading, +0x40 position, +0x2440 -> car data with the speed at +0xBC).
struct CAIDriftCarData { char pad00[0xBC]; float m_speed; };
struct CAIDriftRacer
{
    char            pad00[0x30];
    CVec4           m_forward;
    CVec4           m_pos;
    char            pad50[0x2440 - 0x50];
    CAIDriftCarData *m_car;
};
struct CAIDriftDriver
{
    char            pad000[0x1F4];
    int             m_cornerSide;
    char            pad1F8[0x200 - 0x1F8];
    CVec4           m_targetPoint;
    char            pad210[0x788 - 0x210];
    bool            m_wantsDrift;
    char            pad789[0x7A0 - 0x789];
    CAIDriftRacer  *m_racer;
    char            pad7A4[0x9C0 - 0x7A4];
    float           m_steerAngle;
    char            pad9C4[0xA13 - 0x9C4];
    bool            m_driftRight, m_driftLeft, m_driftHeld;
};

// What 0x1724F0 reads of the driver's racer and its car.
struct CAIDesiredCar
{
    char        pad0000[0x1550];
    bool        m_fullPhysics;                 // +0x1550
    char        pad1551[3];
    signed char m_slot;                 // +0x1554 index into the racer pool
    char        pad1555[3];
    int         m_playerPlace;                 // +0x1558 (3 = special mode)
};
struct CAIDesiredRacer
{
    char            pad0000[0x10DC];
    float           m_time;             // +0x10DC race time
    char            pad10E0[0x134C - 0x10E0];
    int             m_state;            // +0x134C 0 = not racing
    char            pad1350[0x18FA - 0x1350];
    bool            m_crashing;             // +0x18FA
    char            pad18FB[0x1920 - 0x18FB];
    int             m_kind;             // +0x1920
    char            pad1924[0x2440 - 0x1924];
    CAIDesiredCar  *m_car;              // +0x2440
    char            pad2444[0x2450 - 0x2444];
    int             m_attackMode;             // +0x2450
};

// The copy must stay in a helper: written out in Update it changes how `this` reaches TargetSpeedA / TargetSpeedB.
static __forceinline void CopyDriverDir(CB3AIDriver *d)
{
    d->m_wantedDir = ((CAIPlanner *)d)->m_steerDir;
}

extern const int kiRankSlack[7];                        // 0x003A29EC (src/ai/aigaps.cpp: it lies among that file's constants)

// A human player (kind 0) holds one of the few places ahead of `prog`; the slack depends on the category of the first
// player's car.
static __forceinline bool HumanJustAhead(const CRaceProgress *prog)
{
    int category = g_raceState.racerPool[0].progress.carCategory;
    int slack = (category != 8) ? kiRankSlack[category] : 2;
    short rank = prog->rank;
    int lo = rank - slack;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *other = g_raceState.racers[i];
        short r = other->progress.rank;
        if (r >= lo && r < rank && other->progress.kind == 0)
            return true;
    }
    return false;
}

// What CalcSpeedMatchSpeed reads of the two cars (the driver's own at +0x7A0 and the one it is matching at +0x794).
struct CSpeedMatchRacer
{
    char                pad0000[0x10DC];
    float               m_time;         // +0x10DC race time (CRaceProgress::time of the progress block at +0x10D0)
    char                pad10E0[0x11C0 - 0x10E0];
    float               m_boostStartTime;         // +0x11C0
    char                pad11C4[0x11D0 - 0x11C4];
    float               m_boostSize;         // +0x11D0
    float               m_boostFill;         // +0x11D4
    char                pad11D8[0x11EE - 0x11D8];
    bool                m_boosting;         // +0x11EE
    char                pad11EF[0x1394 - 0x11EF];
    int                 m_numLaps;         // +0x1394
    char                pad1398[0x16BC - 0x1398];
    struct CSpeedMatchRacer *m_lastMet;    // +0x16BC (its +0x1920 = kind)
    float               m_lastMetTime;         // +0x16C0
    char                pad16C4[0x1920 - 0x16C4];
    int                 m_kind;         // +0x1920
    char                pad1924[0x19BC - 0x1924];
    signed char         m_slot;         // +0x19BC
    char                pad19BD[0x2440 - 0x19BD];
    struct CSpeedMatchCar *m_car;       // +0x2440
    char                pad2444[0x2450 - 0x2444];
    int                 m_attackMode;         // +0x2450
    CRaceProgress      *Progress() { return &((CRacer *)this)->progress; }
};
// The racer's progress block (+0x10D0) as CalcSpeedMatchSpeed's boost test reads it.
struct CSpeedMatchProg
{
    char  pad000[0xC];
    float time;                         // +0x00C (racer +0x10DC)
    char  pad010[0xF0 - 0x10];
    float boostStartTime;                         // +0x0F0 (racer +0x11C0)
    char  pad0F4[0x11E - 0xF4];
    bool  boosting;                        // +0x11E (racer +0x11EE)
    char  pad11F[0x5EC - 0x11F];
    struct CSpeedMatchRacer *lastMet;   // +0x5EC (racer +0x16BC)
    float lastMetTime;                        // +0x5F0 (racer +0x16C0) a race time, -1 = unset
    bool  BoostedFor(float t) { return boosting && time - boostStartTime > t; }
};
struct CSpeedMatchCar
{
    char  pad00[0x1570];
    float m_boostEndedTime;                       // +0x1570
};
// The racer's CBoostBar (racer+0x119C) as CalcSpeedMatchSpeed compares its two floats.
struct CSpeedMatchSteer
{
    char  pad00[0x34];
    float m_boostSize;                         // +0x34 (racer +0x11D0)
    float m_boostFill;                         // +0x38 (racer +0x11D4)
    float Diff() { return Abs(m_boostSize - m_boostFill); }
};
struct CSpeedMatchDriver
{
    char               pad000[0x790];
    int                m_mode;          // +0x790 how the driver treats the car it matches (0 = none, 1..5)
    CSpeedMatchRacer  *m_target;        // +0x794 the car it is matching
    char               pad798[8];
    CSpeedMatchRacer  *m_racer;         // +0x7A0
};

// 0x00171E30 CB3AIDriver::CalculateSteerAngle (called from Update 0x171A10). Sets m_steerAngle from
// the angle between the wanted direction (+0x7B0) and the car's heading.
// - Slow powerslide (car +0x1550 set and below +0x13AC mph, or m_powerslide 1/2): the heading is the velocity
//   (+ the forward row unless m_cornerStage == 1); the angle (radians) / m_steerDist against the yaw rate +0xD4 gives a
//   counter-steer m_steerAngle = (angle - yawRate) * speed^2 * k, clamped to +-90, with m_yawRateError = yawRate - angle
//   and m_lastSteerAngle = 0.
// - Otherwise: the heading is velocity * (1 - t) + forward * t (t = g_aiTuning "How much carAt affects
//   steering"); m_steerAngle = the angle in degrees, signed by the right row, held against m_lastSteerAngle to a change of
//   at most 2.4 deg away from / 8.1 deg back towards zero per call.
struct CAISteerCar
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_vel;                // +0xC0
    CVec4         m_angVel;             // +0xD0 (+0xD4 yaw rate)
    char          pad0E0[0x204 - 0xE0];
    const CMatrix *m_matrix;            // +0x204
    char          pad208[0x13AC - 0x208];
    float         m_lsdmSpeedLimit;               // +0x13AC powerslide speed limit (mph)
    char          pad13B0[0x1524 - 0x13B0];
    int           m_powerslide;               // +0x1524 drive state
    char          pad1528[0x1550 - 0x1528];
    bool          m_fullPhysics;               // +0x1550

    __forceinline float GetSpeedMph() const { return m_speed * 2.2369363f; }
};
struct CAISteerRacer
{
    char          pad00[0x10];
    CVec4         m_right;              // +0x10 (matrix row 0)
    char          pad20[0x30 - 0x20];
    CVec4         m_at;                 // +0x30 (matrix row 2)
    char          pad40[0x2440 - 0x40];
    CAISteerCar  *m_car;                // +0x2440

    // Members of the racer that read m_car themselves; must stay so, without a car local at the caller.
    __forceinline bool IsCarFlag1550() const { return m_car ? m_car->m_fullPhysics : false; }      // 0x171880 is the game's own copy
    __forceinline bool IsInDrift() const { return m_car->m_powerslide == 2 || m_car->m_powerslide == 1; }
    __forceinline CVec4 GetVelocity() const { return m_car->m_vel; }
};
struct CAISteerDriver
{
    char          pad000[0x1F8];
    int           m_cornerStage;                // +0x1F8
    char          pad1FC[0x7A0 - 0x1FC];
    CAISteerRacer *m_racer;             // +0x7A0
    char          pad7A4[0x7B0 - 0x7A4];
    CVec4         m_wantedDir;                // +0x7B0 wanted direction
    char          pad7C0[0x9C0 - 0x7C0];
    float         m_steerAngle;                // +0x9C0 steering angle
    char          pad9C4[0x9C8 - 0x9C4];
    float         m_steerDist;                // +0x9C8
    float         m_lastSteerAngle;                // +0x9CC last steering angle
    float         m_roadTargetSpeed;                // +0x9D0
    float         m_yawRateError;                // +0x9D4
};
static __forceinline float AISteerDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline float AISteerLenSq(const CVec4 &a)
{
    return LengthSq(a);
}
// The arc cosine: pi/2 - atan2(d, sqrt(1 - d^2)) with d clamped to [-1, 1].
static __forceinline float AISteerAcos(float d)
{
    d = ClampF(d, -1.0f, 1.0f);
    float s = Sqrt(1.0f - d * d);
    return 1.5707964f - ATan2(d, s);
}
// The rate limits' initialisers kAISteerRateUp / kAISteerRateBack: a const float is not a constant expression in C++, so a function
// static initialised from one gets a guard bit and a first-call store (0x754B2C), as in the game.
#include "core/startvalue.h"
extern CAITuning g_aiTuning;

// FUNCTION: 0x001718a0 ?Prepare@CB3AIDriver@@QAE_NXZ
// Resets the driver's steering state (the planner block at driver+0x1A00), then builds
// the profile and difficulty index. Returns false if the planner has no steering to start.
bool CB3AIDriver::Prepare()
{
    m_wantsBoost = false;
    m_goodStart = false;
    m_boostGranted = false;
    m_boostHeld = false;
    m_desiredSpeed = 0.0f;
    m_steerDist = 1.0f;
    m_wantedDir.v = _mm_setzero_ps();
    m_steerAngle = 0.0f;
    m_lastSteerAngle = 0.0f;
    m_roadTargetSpeed = 0.0f;
    m_yawRateError = 0.0f;
    m_driftRight = false;
    m_driftLeft = false;
    m_driftHeld = false;
    m_a16 = false;
    m_aggression = 0.0f;
    m_difficultyShare = 0.0f;
    m_catchupEndLap = 0.0f;
    m_startAggression = 0.0f;
    m_aggressionGain = 0.0f;
    m_maxAggression = 0.0f;
    m_difficulty = 0;
    m_difficultyType = 0;
    m_targetSpeed = 0.0f;
    m_checkpoint = 0xFF;
    m_timeError = 0.0f;
    m_latestTime = -1.0f;
    m_earliestTime = -1.0f;
    m_catchupOver = false;
    memset(m_earliestTimes, 0, sizeof(m_earliestTimes));
    memset(m_latestTimes, 0, sizeof(m_latestTimes));
    m_matchedRacer = 0;
    m_lastSpeed = 0.0f;
    m_lastTargetSpeed = 0.0f;
    m_nextGrantTime = 0.0f;
    m_boostGrantTime = -1.0f;
    m_wasTargetAhead = false;
    m_matchedSpeed = 0.0f;
    m_catchupAccel = 0.0f;
    m_catchupAllowedTime = -1.0f;
    if (!((CAIPlanner *)this)->InitSteering())
        return false;
    GenerateProfile();
    m_difficulty = (unsigned char)CalcDifficultyIndex();
    return true;
}

// FUNCTION: 0x00171a10
// Per-frame update of the AI driver (the planner block at driver+0x1A00): target speed, steering,
// lap-time bookkeeping against the racer's lap, drift, desired speed and the boost grant.
void CB3AIDriver::Update()
{
    unsigned char slot;
    UpdateTargetSpeed();
    ((CAIPlanner *)this)->UpdateSteering(false);
    CRacer *car = m_racer;
    int lap = Clamp(car->progress.lap, 0, 7);
    {
        slot = m_checkpoint;
        {
            if (slot == 0xFF) {
                m_checkpoint = (unsigned char)m_racer->progress.nextCheckpoint;
            } else if (slot != (unsigned char)m_racer->progress.nextCheckpoint) {
                m_timeError = 0.0f;
                if (m_latestTime < 0.0f) {
                    m_latestTime = m_racer->progress.time;
                    m_earliestTime = m_racer->progress.time;
                } else {
                    int s = (signed char) slot;
                    m_latestTime = m_latestTimes[s][lap] + m_latestTime;
                    if (m_racer->progress.time > m_latestTime)
                        m_timeError = m_latestTime - m_racer->progress.time;
                    m_earliestTime = m_earliestTimes[s][lap] + m_earliestTime;
                    if (m_racer->progress.time < m_earliestTime)
                        m_timeError = m_earliestTime - m_racer->progress.time;
                }
                m_checkpoint = m_racer->progress.nextCheckpoint;
            }
        }
    }
    CopyDriverDir(this);
    m_steerDist = ((CAIPlanner *)this)->m_steerDist;
    m_wantedDir.Normalise();
    CalculateSteerAngle();
    CheckForDrift();
    CalculateDesiredSpeed();
    UpdateBoostGrant();
    if (m_timeError > 0.0f && m_catchupOver)
        if (m_catchupOver) {
            m_racer->progress.car->m_aheadOfTime = 1;
        }
}

// FUNCTION: 0x00171be0 ?CheckForDrift@CB3AIDriver@@QAEXXZ
// Decides whether the AI should start a drift: mode 4 with the steering angle negative or mode 2 with it
// positive, and the target point on the matching side of the car's heading.
void CB3AIDriver::CheckForDrift()
{
    CAIDriftDriver *d = (CAIDriftDriver *)this;
    d->m_driftRight = false;
    d->m_driftLeft = false;
    if (!d->m_wantsDrift)
        return;
    float t;
    CVec4 diff;
    if (d->m_cornerSide == 4 && 0.0f > d->m_steerAngle) {
        CAIDriftRacer *car = d->m_racer;
        d->m_driftRight = true;
        d->m_driftLeft = false;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_targetPoint.v, car->m_pos.v);
        side.v = AIDriftCross(diff.v, g_vecUp.v);
        if (car->m_forward.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_car->m_speed;
    } else if (d->m_cornerSide == 2 && d->m_steerAngle > 0.0f) {
        CAIDriftRacer *car = d->m_racer;
        d->m_driftRight = false;
        d->m_driftLeft = true;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_targetPoint.v, car->m_pos.v);
        side.v = AIDriftCross(g_vecUp.v, diff.v);
        if (car->m_forward.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_car->m_speed;
    } else {
        return;
    }
    // Must stay two tests, each with its own store and return.
    if (g_aiTuning.m_timeUntilHitApexDriftingSeconds > t) {
        d->m_driftHeld = true;
        return;
    } else if (-g_aiTuning.m_angleDriftStarted > d->m_steerAngle) {
        d->m_driftHeld = true;
        return;
    }
none:
    d->m_driftHeld = false;
}

// FUNCTION: 0x00171d90
// Grants the boost the AI has been waiting for (m_boostGrantTime reached) and tracks the request flags.
void CB3AIDriver::UpdateBoostGrant()
{
    if (m_boostGrantTime != -1.0f) {
        if (m_boostGrantTime < g_worldTime)
            m_boostGrantTime = -1.0f;
        m_boostGranted = true;
    }
    if (m_boostGranted) {
        CRacer *car = m_racer;
        float amount = car->progress.boostBar.m_size;
        car->progress.boostBar.Add(amount);
        m_wantsBoost = false;
        m_boostGranted = false;
        m_boostHeld = true;
        return;
    }
    m_boostHeld = m_wantsBoost != false;
    m_wantsBoost = false;
    m_boostGranted = false;
}
// FUNCTION: 0x00171e30 ?CalculateSteerAngle@CB3AIDriver@@QAEXXZ
// What it does stands above CAISteerCar. A very sensitive match; must stay as it is:
// - the car is read through d->m_racer at each use, without a local;
// - h is set in both arms of the switch;
// - each of the four gain arms has its own `sp`, multiplies one factor per statement and stores m_steerAngle itself;
// - even the names and number of the file's helpers matter (they decide the order of the last two sums).
void CB3AIDriver::CalculateSteerAngle()
{
    // Not const: the game reads them from memory at every use.
    static float kAISteerGainB = 0.01f;         // 0x41A510
    static float kAISteerGainA = 0.04f;         // 0x41A50C
    static float kAISteerOppSign = 1.0f;        // 0x41A508: the gain when angle and yaw rate differ in sign
    CAISteerDriver *d = (CAISteerDriver *)this;
    d->m_yawRateError = 0.0f;
    // A powerslide the car can still steer in: slow enough, or in drive state 1 / 2.
    if (d->m_racer->IsCarFlag1550()
        && (d->m_racer->m_car->m_lsdmSpeedLimit >= d->m_racer->m_car->GetSpeedMph() || d->m_racer->IsInDrift())) {
        CVec4 vel = d->m_racer->m_car->m_vel;
        CVec4 fwd;
        fwd.v = d->m_racer->m_car->m_matrix->row[2].v;
        CVec4 h;
        switch (d->m_cornerStage) {                     // must stay a switch
        case 1:
            h = vel;
            break;
        default:
            h = Vec4Add(vel, fwd);
            break;
        }
        if (AISteerLenSq(h) < 2.3283064e-10f)
            h = fwd;
        else
            h.Normalise();
        float angle = AISteerAcos(AISteerDot(d->m_wantedDir, h));
        CVec4 c = Vec4Cross(h, d->m_racer->m_car->m_matrix->row[0]);
        if (AISteerLenSq(c) < 2.3283064e-10f)
            c = Vec4Cross(h, fwd);
        CVec4 up = Vec4Cross(c, h);
        up.Normalise();
        if (AISteerDot(up, d->m_wantedDir) < 0.0f)
            angle = 0.0f - angle;
        angle = angle / d->m_steerDist;
        CVec4 av = d->m_racer->m_car->m_angVel;
        float yaw = av.y;
        // The signs as +-1.0 by bit masking; must be one volatile union for both (as in aibehaviour.cpp).
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = angle;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sa = s.f;
        s.f = yaw;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float k = 1.0f;
        if (sa != s.f)
            k = kAISteerOppSign;
        d->m_yawRateError = yaw - angle;
        // Counter-steer: gain B while the turn is too weak for the wanted angle, gain A when the car turns too much.
        float r;
        if (yaw > 0.0f) {
            if (angle > yaw) {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainB;
                d->m_steerAngle = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_steerAngle = r;
            }
        } else {
            if (angle > yaw) {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_steerAngle = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= k;
                r *= kAISteerGainB;
                r *= sp;
                r *= sp;
                d->m_steerAngle = r;
            }
        }
        float now = d->m_steerAngle;
        if (now > 90.0f)
            d->m_steerAngle = 90.0f;
        if (-90.0f > d->m_steerAngle)
            d->m_steerAngle = -90.0f;
        d->m_lastSteerAngle = 0.0f;
        return;
    }
    float t = g_aiTuning.m_carAtAffectsSteering;
    float u = 1.0f - t;
    CVec4 vel = d->m_racer->GetVelocity();
    CVec4 h = Vec4Add(CVec4(_mm_mul_ps(vel.v, _mm_load1_ps(&u))), CVec4(_mm_mul_ps(d->m_racer->m_at.v, _mm_load1_ps(&t))));
    h.Normalise();
    float dot = AISteerDot(d->m_wantedDir, h);
    d->m_steerAngle = dot;
    float angle = AISteerAcos(dot) * 57.29578f;
    d->m_steerAngle = angle;
    if (AISteerDot(d->m_racer->m_right, d->m_wantedDir) < 0.0f)
        d->m_steerAngle = 0.0f - angle;
    static float s_up = kAISteerRateUp;         // 0x754B28 (function static, guard bit 1 of 0x754B2C)
    static float s_back = kAISteerRateBack;     // 0x754B24 (function static, guard bit 2)
    float delta = d->m_steerAngle - d->m_lastSteerAngle;          // m_lastSteerAngle must be read again at each use
    if (d->m_lastSteerAngle > 0.0f) {
        if (delta > s_up)
            d->m_steerAngle = d->m_lastSteerAngle + s_up;
        if (0.0f - s_back > delta)
            d->m_steerAngle = d->m_lastSteerAngle - s_back;
    } else {
        if (delta > s_back)
            d->m_steerAngle = d->m_lastSteerAngle + s_back;
        if (0.0f - s_up > delta)
            d->m_steerAngle = d->m_lastSteerAngle - s_up;
    }
    d->m_lastSteerAngle = d->m_steerAngle;
}

// FUNCTION: 0x001724f0
// Picks the speed the driver aims for this frame (m_desiredSpeed): the road speed limited by the steering angle
// (SpeedForSteering), then by the lane's target speed (TargetSpeedA, when the car is in the special mode and
// its slot's racer flag is set), or while racing as a catch-up / speed-match value, floored at the tuned minimum;
// finally eased down when the steering rate (m_yawRateError) is high.
void CB3AIDriver::CalculateDesiredSpeed()
{
    bool useTarget = false;
    CAIDesiredRacer *racer = (CAIDesiredRacer *)m_racer;
    if (!AIOwnerCarFlag(AIOwner(m_racer))) {
        if (racer->m_car->m_playerPlace == 3) {
            const CAIDesiredRacer *slot;
            if (g_raceState.numLocal == 0)
                slot = 0;
            else
                slot = (const CAIDesiredRacer *)&g_raceState.racerPool[racer->m_car->m_slot];
            if (slot->m_crashing)
                useTarget = true;
        }
    }
    float road = SpeedForSteering(((CAIPlanner *)this)->m_speedLimit);
    float speed = road;
    m_roadTargetSpeed = road;
    m_desiredSpeed = road;
    racer = (CAIDesiredRacer *)m_racer;
    if (racer->m_state == 0) {
        float cap = kr50MilesPerHour;       // 0x005A9770
        m_desiredSpeed = cap;
        m_desiredSpeed = MinF(cap, speed);
    } else if (racer->m_kind == 1 && !useTarget) {
        speed = CalcSpeedMatchSpeed(speed);
        m_desiredSpeed = speed;
        racer = (CAIDesiredRacer *)m_racer;
        if (!m_catchupOver && racer->m_time > m_catchupAllowedTime)
            m_desiredSpeed = CalcCatchupSpeed(speed);
        else
            m_catchupAccel = 0.0f;
        racer = (CAIDesiredRacer *)m_racer;
        if (racer->m_attackMode != 1)
            m_desiredSpeed = MaxF(m_desiredSpeed, g_aiTuning.m_minSpeedMps);
        else
            m_desiredSpeed = MaxF(m_desiredSpeed, 0.0f);
        useTarget = false;
    }
    if (useTarget)
        m_desiredSpeed = MinF(m_desiredSpeed, TargetSpeedA());
    if (Abs(m_yawRateError) > 1.0f) {
        float k = ClampF(Abs(m_yawRateError) * 0.125f, 0.0f, 1.0f);
        m_desiredSpeed = (1.0f - k) * m_desiredSpeed;
    }
}

// FUNCTION: 0x00172780
// qsort comparator: entries with the flag m_isAI set (computer drivers) come first, then by m_difficulty, then by m_index.
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b)
{
    if (a->m_isAI == b->m_isAI) {
        int x = a->m_difficulty;
        int y = b->m_difficulty;
        if (x == y) {
            x = a->m_index;
            y = b->m_index;
        }
        return x - y;
    }
    return a->m_isAI ? -1 : 1;
}

// FUNCTION: 0x001727c0 ?CalcDifficultyIndex@CB3AIDriver@@QAEHXZ
// Ranks the racers (computer drivers first, then by byte +0x97 of their car's record) and returns this car's place.
// numRacers must be read again at each use, without a local.
int CB3AIDriver::CalcDifficultyIndex()
{
    CAISortEntry entries[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        unsigned v = 0;
        if (i < g_trackDataTables[7])
            v = ((CAIProfileRec *)g_trackDataTables[3])[i].m_difficulty;
        entries[i].m_difficulty = v;
        entries[i].m_index = i;
        entries[i].m_isAI = g_raceState.racers[i]->progress.kind == 1;
    }
    qsort(entries, g_raceState.numRacers, sizeof(CAISortEntry), (int (*)(const void *, const void *))CompareSortEntries);
    int idx;
    for (idx = 0; idx < g_raceState.numRacers; idx++) {
        if (entries[idx].m_index == (signed char)m_racer->progress.slot)
            return idx;
    }
    return 0;
}

// FUNCTION: 0x00172870 ?GenerateProfile@CB3AIDriver@@QAEXXZ
// Builds the driver's speed profile: the 8 x entry-count tables at +0x7C0 / +0x8C0 (index j * 8 + i) and
// the handicap values at +0x9E0..+0x9F8. Free-for-all uses fixed values, a car with a
// record blends its two weight tables over the road entries, otherwise the road speed is scaled by the
// top / minimum speed.
void CB3AIDriver::GenerateProfile()
{
#define T7(j, i) (m_earliestTimes[j][i])
#define T8(j, i) (m_latestTimes[j][i])
#define ROAD ((CAIProfileRoad *)g_trackDataTables[0])
    if (m_racer->progress.attackMode == 1) {
        m_catchupEndLap = 1.0f;
        m_startAggression = 1.0f;
        m_aggressionGain = 1.0f;
        m_maxAggression = 1.0f;
        m_aggression = 1.0f;
        m_goodStart = false;
        m_difficultyType = 2;
        for (int i = 0; i < 8; i++)
            for (unsigned j = 0; j < ROAD->m_count; j++) {
                T7(j, i) = 0.0f;
                T8(j, i) = 100000.0f;
            }
        return;
    }
    if (g_trackDataTables[0]) {
        int slot;
        if (g_trackDataTables[3] != 0 && (slot = (signed char)m_racer->progress.slot) <g_trackDataTables[7]) {
            const CAIProfileRec *rec = (const CAIProfileRec *)g_trackDataTables[3] + slot;
            m_difficultyShare = rec->m_difficulty * kHundredth;
            m_catchupEndLap = rec->m_catchupEnd * kHundredth;
            m_startAggression = kHundredth * rec->m_aggression;
            m_aggressionGain = rec->m_aggressionGain * kHundredth;
            m_maxAggression = rec->m_maxAggression * kHundredth;
            m_aggression = m_startAggression;
            m_difficultyType = rec->m_difficultyType;
            m_goodStart = (rec->m_flags & 1) == 1;
            int laneCount = ((CSnapSessionSlots *)g_session)->GetLapCount();
            if (laneCount == 0) {
                laneCount = 1;
            }
            unsigned total = ROAD->m_count * laneCount;
            for (int lane = 0; lane < laneCount; lane++) {
                for (unsigned entry = 0; entry < ROAD->m_count; entry++) {
                    unsigned weightIdx = ((ROAD->m_count * lane + entry) * 16) / total;
                    const CAIProfileEntry *e = &ROAD->m_entries[entry];
                    float weightB = rec->m_wB[weightIdx];
                    float weightA = rec->m_wA[weightIdx];
                    T7(entry, lane) = LerpF(e->m_b, e->m_a, weightB);
                    T8(entry, lane) = LerpF(e->m_b, e->m_a, weightA);
                }
            }
        } else {
            g_game.IsCrashMode();
            m_catchupEndLap = 0.0f;
            m_aggressionGain = 0.1f;
            m_startAggression = 0.0f;
            m_maxAggression = 1.0f;
            m_aggression = 0.0f;
            m_difficultyType = 1;
            m_goodStart = false;
            for (int lane = 0; lane < 8; lane++) {
                for (unsigned entry = 0; entry < ROAD->m_count; entry++) {
                    const CAIProfileEntry *e = &ROAD->m_entries[entry];
                    T7(entry, lane) = e->m_speed / g_aiTuning.m_topSpeedMps;
                    T8(entry, lane) = e->m_speed / g_aiTuning.m_minSpeedMps;
                }
            }
        }
    }
#undef ROAD
#undef T7
#undef T8
}

// FUNCTION: 0x00172bc0 ?TargetSpeedA@CB3AIDriver@@QAEMXZ
// Speed the driver wants from the pickup-state record for its lane; falls back to the minimum speed when there is
// no road speed. Table of per-lap float offsets at +0x8C0 (8 per entry).
float CB3AIDriver::TargetSpeedA()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    const CAIProfileRoad *rec = (const CAIProfileRoad *)g_trackDataTables[0];
    if (rec && d->m_checkpoint >= 0 && (int)rec->m_count) {
        int idx = Min(d->m_checkpoint, (int)rec->m_count - 1);
        const CAIProfileEntry *e = ((const CAIProfileRoad *)g_trackDataTables[0])->m_entries + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_minSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->GetLapCount();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_timeError,-krMaxTargetShift, krMaxTargetShift);
        float k = m_latestTimes[idx][lap] + adj;
        if (k < kHundredth)
            k = kHundredth;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_minSpeedMps;
}

// FUNCTION: 0x00172d20 ?TargetSpeedB@CB3AIDriver@@QAEMXZ
// Same as TargetSpeedA with the per-lap table at +0x7C0 and the top speed as the fallback.
float CB3AIDriver::TargetSpeedB()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    const CAIProfileRoad *rec = (const CAIProfileRoad *)g_trackDataTables[0];
    if (rec && d->m_checkpoint >= 0 && (int)rec->m_count) {
        int idx = Min(d->m_checkpoint, (int)rec->m_count - 1);
        const CAIProfileEntry *e = ((const CAIProfileRoad *)g_trackDataTables[0])->m_entries + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_topSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->GetLapCount();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_timeError,-krMaxTargetShift, krMaxTargetShift);
        float k = m_earliestTimes[idx][lap] + adj;
        if (k < kHundredth)
            k = kHundredth;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_topSpeedMps;
}

// FUNCTION: 0x00172e80
// Speed the driver wants given the road's speed `speed` (called from CalculateDesiredSpeed 0x1724F0): slower the
// harder it steers, never above the road speed or the cap at +0xA08.
float CB3AIDriver::SpeedForSteering(float speed)
{
    const CAISpeedDriverView *d = (const CAISpeedDriverView *)this;
    float k = MaxF(0.0f, 1.0f - Abs(d->m_steerAngle) / g_aiTuning.m_angleWantMinSpd);
    int mode = d->m_racer->m_car->m_mode;
    float want = (mode == 2 || mode == 1) ? speed : k * speed;
    float v = g_aiTuning.m_minSpeedMps + want;
    float r;
    if (d->m_drifting) {
        v *= krBoostSpeedShare;
        r = MinF(v, speed);
    } else
        r = MinF(v, speed);
    return MinF(r, d->m_targetSpeed);
}

// FUNCTION: 0x00172fa0 ?CalcSpeedMatchSpeed@CB3AIDriver@@QAEMM@Z
// The speed the driver aims for while matching another car's pace: the target car's speed adjusted by their
// gap, the lap distances and the tuned thresholds. Sets the boost request (m_wantsBoost), the "ahead"
// memory (m_wasTargetAhead) and the remembered target (m_matchedRacer). Modes 1/2/3 simply follow the target's
// speed or the road speed, mode 4 is the full catch-up logic, mode 5 clamps to +-1 of the own speed.
float CB3AIDriver::CalcSpeedMatchSpeed(float speed)
{
    CSpeedMatchDriver *d = (CSpeedMatchDriver *) this;
    if (d->m_mode == 0) {
        m_matchedRacer = 0;
        return speed;
    }
    float speedA = g_slotCars[d->m_racer->m_slot].car->velocity.w;
    float speedB = g_slotCars[d->m_target->m_slot].car->velocity.w;
    float gap = CarGapAhead((const CCarEntity *) d->m_racer, (const CCarEntity *) d->m_target);
    bool ahead = gap > 0.0f;
    float adj = ClampF(gap * 0.01f, -1.0f, 1.0f) * speedB;
    float matched = MaxF(g_aiTuning.m_minSpeedMps, adj + speedB);
    if (d->m_mode == 5) {
        float r = ClampF(matched, speedA - 1.0f, speedA + 1.0f);
        m_matchedSpeed = r;
        m_matchedRacer = 0;
        CSpeedMatchRacer *t_0 = d->m_target;
        bool boost = false;
        if (t_0->m_boosting && ((CSpeedMatchProg *) t_0->Progress())->BoostedFor(1.5f)) {
            boost = true;
        }
        m_wantsBoost = boost;
        m_boostGranted = boost;
        return r;
    }
    if (d->m_mode == 4) {
        float steerDiff = ((CSpeedMatchSteer *)&((CRacer *) d->m_racer)->progress.boostBar)->Diff();
        CSpeedMatchRacer *me = d->m_racer;
        CRaceProgress *mp = &((CRacer *) me)->progress;
        bool flag = true;
        // Must stay: +0x16C0 is read through mp (+0x5F0), numLaps through me (+0x1394), and the target's LapDistance
        // below through d->m_target, not `t`.
        if (((CSpeedMatchProg *) mp)->lastMetTime != -1.0f && !(mp->time > ((CSpeedMatchProg *) mp)->lastMetTime + 1.0f)) {
            CSpeedMatchRacer *other = ((CSpeedMatchProg *) mp)->lastMet;
            if (other && other->m_kind == 0)
                flag = false;
        }
        if (d->m_target->Progress()->LapFraction() == 0.0f && me->m_numLaps > 0 && g_trackDataTables[0])
            flag = false;
        float result = speed;
        CSpeedMatchRacer *t = d->m_target;
        if (me->m_attackMode != 1) {
            float myDist = mp->LapDistance();
            float tDist = d->m_target->Progress()->LapDistance();
            float dd = tDist - myDist;
            if (m_matchedRacer == t) {
                bool done = false;
                float pred = tDist + (speedB + 5.0f) - (myDist + speedA);
                if (flag && dd > 0.0f) {
                    result = g_aiTuning.m_topSpeedMps;
                    m_wantsBoost = true;
                    done = true;
                }
                if (!done) {
                    if (dd < 10.0f && pred > 10.0f) {
                        if (speedA - speedB > 13.4112f) {
                            m_wantsBoost = true;
                        }
                    }
                    float want = MaxF(speedB, pred + speedA);
                    result = want;
                    if (Abs(dd) > g_aiTuning.m_closeTargetCarProperSpeedMatching) {
                        if (dd > 0.0f)
                            result = want * 2.0f;
                        else
                            result = MaxF(want * g_aiTuning.m_slowerThanPlayerDriveWhileSpeed, speed - 20.0f);
                    }
                }
            } else {
                m_wasTargetAhead = ahead;
            }
            m_matchedRacer = d->m_target;
            m_lastSpeed = speedA;
            m_lastTargetSpeed = speedB;
        } else {
            result = matched;
            if (m_matchedRacer == t) {
                if (m_wasTargetAhead && flag) {
                    if (gap > m_aggression * g_aiTuning.m_extraDistanceFrontBoostRelativeAggression + g_aiTuning.m_farFrontBoostSpeedMatchingPlayer) {
                        result = g_aiTuning.m_topSpeedMps;
                        m_wantsBoost = true;
                    }
                }
            } else {
                m_wasTargetAhead = ahead && gap > 10.0f;
                m_matchedRacer = t;
            }
        }
        if (m_wantsBoost) {
            if (m_boostGrantTime == -1.0f) {
                if (g_worldTime > m_nextGrantTime) {
                    m_boostGrantTime = g_worldTime + 2.0f;
                    m_nextGrantTime = m_boostGrantTime + 2.0f;
                }
            }
        }
        if (m_boostHeld && !m_wantsBoost) {
            d->m_racer->m_car->m_boostEndedTime = g_worldTime + 1.0f;
        }
        return result;
    }
    m_matchedRacer = 0;
    if (d->m_mode != 3) {
        if (!ahead) {
            if (d->m_mode != 2)
                goto road;
        } else {
            if (d->m_mode != 1)
                goto road;
        }
    }
    return g_slotCars[d->m_target->m_slot].car->velocity.w;
road:
    return speed;
}

// FUNCTION: 0x001734c0
// Rubber-band speed for the AI: speed + 45 when a human player is within a few places ahead (the
// slack depends on the game mode; m_catchupAccel gets the boost scale then), otherwise the speed unchanged.
// A driver past its lap-fraction trigger (m_catchupEndLap) resets its catch-up latch (m_timeError/m_catchupOver) instead.
float CB3AIDriver::CalcCatchupSpeed(float speed)
{
    CONV_STACK_THIS();
    CRacer *racer = m_racer;
    CRaceProgress *prog = &racer->progress;
    m_catchupAccel = 0.0f;
    float frac;
    if (prog->lapStart != -1.0f && prog->numLaps > 0)
        frac = prog->LapProgress() / RaceLength(prog->numLaps);
    else
        frac = 0.0f;
    if (frac >= m_catchupEndLap && !m_catchupOver) {
        m_timeError = 0.0f;
        m_catchupOver = true;
        return speed;
    }
    CAIOwner *o = AIOwner(racer);
    CCarEntity *car;
    bool chase = false;                 // must stay a flag with one exit below
    switch (o->m_attackMode) {
    case 0:
        car = o->m_car;
        if (car->m_playerPlace == 3 && HumanJustAhead(prog))
            chase = true;
        break;
    case 1:
        car = o->m_car;
        if (car->m_playerPlace == 3)
            chase = true;
        break;
    }
    if (!chase)
        return speed;
    if (AIOwnerCarFlag(AIOwner(m_racer))) {
        // Must stay: speed raised between the boost's load and its two steps, m_racer read again above.
        float boost = o->m_car->m_distanceShare;   // through the owner, not `car`
        speed = speed + krChaseSpeed;
        boost *= 17.8816f;
        boost += 17.8816f;
        m_catchupAccel = boost;
    } else {
        speed = g_aiTuning.m_topSpeedMps + krChaseSpeed;
    }
    return speed;
}

// FUNCTION: 0x00173690
// Chooses the speed the driver aims for (m_targetSpeed).
void CB3AIDriver::UpdateTargetSpeed()
{
    CONV_STACK_THIS();
    float a = TargetSpeedA();
    float b = TargetSpeedB();
    CAIOwner *o = AIOwner(m_racer);
    if (AIOwnerCarFlag(o)) {
        if (m_catchupOver) {
            CRacer *target;
            if (g_raceState.numLocal == 0)
                target = 0;
            else
                target = &g_raceState.racerPool[((CAIDriver *)m_racer)->m_car->m_comparedPlayer];
            float lim = AIOwner(target)->m_car->m_speed - 4.4704f;
            m_targetSpeed = MaxF(lim, a);
        } else {
            m_targetSpeed = g_aiTuning.m_topSpeedMps;
        }
    } else {
        float r = b;
        if (AIOwner(m_racer)->m_car->m_playerPlace == 2)
            r = a;
        m_targetSpeed = r;
    }
}
