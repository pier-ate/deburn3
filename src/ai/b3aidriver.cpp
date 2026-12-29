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
const float krDriftSpeedShare = 1.45f;                                  // 0x003A2AB4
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
#include "camera/trackdata.h"
#include "vehicle/snapshotbuffer.h"
#include "game/b3game.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/cargap.h"
#include "audio/sound3d.h"
#include <math.h>

// Whether the racer's car is near enough to a local player to be simulated in full.
static __forceinline bool HasFullPhysics(CRacer *racer)
{
    return racer->progress.car && racer->progress.car->m_fullPhysics;
}

// The 0x98-byte per-car record at g_trackDataTables[3]: how the car drives in each sixteenth of the race.
struct CAIProfileRec
{
    char          pad00[0x10];
    float         m_latestWeights[16];  // +0x10 where the latest time lies between the checkpoint's two times
    float         m_earliestWeights[16]; // +0x50 the same for the earliest time
    unsigned char m_aggression, m_maxAggression, m_aggressionGain, m_catchupEnd;     // +0x90
    signed char   pad94;                // +0x94 -2, -1, 1 or 2 in the tracks' files, but nothing reads it
    signed char   m_difficultyType;
    unsigned char m_flags, m_difficulty;
};
static __forceinline __m128 AIDriftCross(__m128 a, __m128 b)
{
    __m128 aYzx = _mm_shuffle_ps(a, a, 0xC9);
    __m128 bZxy = _mm_shuffle_ps(b, b, 0xD2);
    __m128 aZxy = _mm_shuffle_ps(aYzx, aYzx, 0xC9);
    __m128 bYzx = _mm_shuffle_ps(bZxy, bZxy, 0xD2);
    return _mm_sub_ps(_mm_mul_ps(aYzx, bZxy), _mm_mul_ps(aZxy, bYzx));
}

// The copy must stay in a helper: written out in Update it changes how `this` reaches LatestTimeSpeed / EarliestTimeSpeed.
static __forceinline void CopyDriverDir(CB3AIDriver *d)
{
    d->m_wantedDir = ((CAIPlanner *)d)->m_steerDir;
}

extern const int kiRankSlack[7];                        // 0x003A29EC (src/ai/aigaps.cpp: it lies among that file's constants)

// A human player holds one of the few places ahead of `prog`; the slack depends on the category of the first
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
        if (r >= lo && r < rank && other->progress.kind == RACERKIND_PLAYER)
            return true;
    }
    return false;
}

// Whether the racer has been boosting for longer than `seconds`.
static inline bool BoostedFor(const CRaceProgress *prog, float seconds)
{
    return prog->boostBar.m_boosting && prog->time - prog->boostBar.m_startTime > seconds;
}
// How much boost the bar still lacks.
static inline float BoostMissing(const CBoostBar *bar)
{
    return Abs(bar->m_size - bar->m_fill);
}

// 0x00171E30 CB3AIDriver::CalculateSteerAngle (called from Update 0x171A10). Sets m_steerAngle from
// the angle between the wanted direction (+0x7B0) and the car's heading.
// - Simulated in full (car +0x1550, near a player) and slow (below +0x13AC mph) or in a powerslide: the heading is the
//   velocity (+ the forward row unless it heads for a corner's apex); the angle (radians) / m_steerTime against the yaw rate +0xD4 gives a
//   counter-steer m_steerAngle = (angle - yawRate) * speed^2 * k, clamped to +-90, with m_yawRateError = yawRate - angle
//   and m_lastSteerAngle = 0.
// - Otherwise: the heading is velocity * (1 - t) + forward * t (t = g_aiTuning "How much carAt affects
//   steering"); m_steerAngle = the angle in degrees, signed by the matrix's first row (positive: to the left), held against m_lastSteerAngle to a change of
//   at most 2.4 deg away from / 8.1 deg back towards zero per call.
// ONLY-MATCHING: the three structs describe CCarEntity, CRacer and CB3AIDriver once more. With the full classes the last two sums
// of the function (m_lastSteerAngle + s_up, + s_back) come out with their operands in other registers.
struct CAISteerCar
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_vel;                // +0xC0 the direction it moves in, a unit vector (CCarEntity::m_direction)
    CVec4         m_angVel;             // +0xD0 (+0xD4 yaw rate)
    char          pad0E0[0x204 - 0xE0];
    const CMatrix *m_matrix;            // +0x204
    char          pad208[0x13AC - 0x208];
    float         m_lsdmSpeedLimit;               // +0x13AC powerslide speed limit (mph)
    char          pad13B0[0x1524 - 0x13B0];
    int           m_powerslide;               // +0x1524 EPowerslide
    char          pad1528[0x1550 - 0x1528];
    bool          m_fullPhysics;               // +0x1550

    __forceinline float GetSpeedMph() const { return m_speed * 2.2369363f; }
};
// The racer (CRacer) as the steering reads it: which way its car points, and the car.
struct CAISteerRacer
{
    char          pad00[0x10];
    CVec4         m_left;              // +0x10 (matrix row 0, which points to the car's left)
    char          pad20[0x30 - 0x20];
    CVec4         m_at;                 // +0x30 (matrix row 2)
    char          pad40[0x2440 - 0x40];
    CAISteerCar  *m_car;                // +0x2440

    // Members of the racer that read m_car themselves; must stay so, without a car local at the caller.
    __forceinline bool IsCarFlag1550() const { return m_car ? m_car->m_fullPhysics : false; }      // 0x171880 is the game's own copy
    __forceinline bool IsInDrift() const { return m_car->m_powerslide == POWERSLIDE_RIGHT || m_car->m_powerslide == POWERSLIDE_LEFT; }
    __forceinline CVec4 GetVelocity() const { return m_car->m_vel; }
};
// The driver (CB3AIDriver) as the steering reads it, with a field of the planner before it, whose place it shares.
struct CAISteerDriver
{
    char          pad000[0x1F8];
    int           m_cornerStage;                // +0x1F8 ECornerStage
    char          pad1FC[0x7A0 - 0x1FC];
    CAISteerRacer *m_racer;             // +0x7A0
    char          pad7A4[0x7B0 - 0x7A4];
    CVec4         m_wantedDir;                // +0x7B0 wanted direction
    char          pad7C0[0x9C0 - 0x7C0];
    float         m_steerAngle;                // +0x9C0 steering angle
    char          pad9C4[0x9C8 - 0x9C4];
    float         m_steerTime;                // +0x9C8 seconds to the point it steers at (the planner's m_steerTime)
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
// Resets the driver's steering state and its planner (the first part of the same object, at racer+0x1A00), then builds
// the profile and difficulty index. Returns false if the planner has no steering to start.
bool CB3AIDriver::Prepare()
{
    m_wantsBoost = false;
    m_goodStart = false;
    m_boostGranted = false;
    m_boostHeld = false;
    m_desiredSpeed = 0.0f;
    m_steerTime = 1.0f;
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
    m_catchupEndShare = 0.0f;
    m_startAggression = 0.0f;
    m_aggressionGain = 0.0f;
    m_maxAggression = 0.0f;
    m_difficulty = 0;
    m_difficultyType = HITSTEER_WRONG_WAY;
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
// Per-frame update of the AI driver and its planner: target speed, steering,
// how early or late it was at the checkpoint just passed (m_timeError), drift, desired speed and the boost grant.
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
    m_steerTime = ((CAIPlanner *)this)->m_steerTime;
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
// Decides whether the AI should start a drift: the corner's outside is the left of the road (side 0, m_cornerSide) with the steering
// angle negative (to the right), or the right with it positive, and the target point is on the matching side of the car's heading.
// The drift starts (m_driftHeld) close enough to the corner or at a large enough angle; the second test has no Abs, so it
// can only pass for a right drift (probably a mistake in the original). With the tuning's built-in time for the first test, 0 s,
// that one never passes, so no left drift starts at all.
void CB3AIDriver::CheckForDrift()
{
    CAIPlanner *planner = (CAIPlanner *)this;
    m_driftRight = false;
    m_driftLeft = false;
    if (!planner->m_wantsDrift)
        return;
    float t;
    CVec4 diff;
    if (planner->m_cornerSide == CORNERSIDE_SIDE0 && 0.0f > m_steerAngle) {
        CRacer *racer = m_racer;
        m_driftRight = true;
        m_driftLeft = false;
        CVec4 side;
        diff.v = _mm_sub_ps(planner->m_targetPoint.v, racer->Position().v);
        side.v = AIDriftCross(diff.v, g_vecUp.v);
        if (racer->At().Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / racer->progress.car->m_speed;
    } else if (planner->m_cornerSide == CORNERSIDE_SIDE1 && m_steerAngle > 0.0f) {
        CRacer *racer = m_racer;
        m_driftRight = false;
        m_driftLeft = true;
        CVec4 side;
        diff.v = _mm_sub_ps(planner->m_targetPoint.v, racer->Position().v);
        side.v = AIDriftCross(g_vecUp.v, diff.v);
        if (racer->At().Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / racer->progress.car->m_speed;
    } else {
        return;
    }
    // Drift now? Must stay two tests, each with its own store and return.
    if (g_aiTuning.m_timeUntilHitApexDriftingSeconds > t) {
        m_driftHeld = true;
        return;
    } else if (-g_aiTuning.m_angleDriftStarted > m_steerAngle) {
        m_driftHeld = true;
        return;
    }
none:
    m_driftHeld = false;
}

// FUNCTION: 0x00171d90
// Fills the AI's boost bar in every frame until m_boostGrantTime has passed (2 s from the request), or once when
// m_boostGranted asks for it, and tracks the request flags.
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
// - the car is read through driver->m_racer at each use, without a local;
// - heading is set in both arms of the switch;
// - each of the four gain arms has its own `speed`, multiplies one factor per statement and stores m_steerAngle itself;
// - even the names and number of the file's helpers matter (they decide the order of the last two sums).
void CB3AIDriver::CalculateSteerAngle()
{
    // Not const: the game reads them from memory at every use.
    static float kAISteerGainB = 0.01f;         // 0x41A510
    static float kAISteerGainA = 0.04f;         // 0x41A50C
    static float kAISteerOppSign = 1.0f;        // 0x41A508: the gain when angle and yaw rate differ in sign
    CAISteerDriver *driver = (CAISteerDriver *)this;
    driver->m_yawRateError = 0.0f;
    // A car simulated in full that is slow enough, or in a powerslide to the left or right.
    if (driver->m_racer->IsCarFlag1550()
        && (driver->m_racer->m_car->m_lsdmSpeedLimit >= driver->m_racer->m_car->GetSpeedMph() || driver->m_racer->IsInDrift())) {
        CVec4 vel = driver->m_racer->m_car->m_vel;
        CVec4 fwd;
        fwd.v = driver->m_racer->m_car->m_matrix->row[2].v;
        CVec4 heading;
        switch (driver->m_cornerStage) {                     // must stay a switch
        case CORNERSTAGE_APEX:
            heading = vel;
            break;
        default:
            heading = Vec4Add(vel, fwd);
            break;
        }
        if (AISteerLenSq(heading) < 2.3283064e-10f)
            heading = fwd;
        else
            heading.Normalise();
        float angle = AISteerAcos(AISteerDot(driver->m_wantedDir, heading));
        CVec4 upward = Vec4Cross(heading, driver->m_racer->m_car->m_matrix->row[0]);
        if (AISteerLenSq(upward) < 2.3283064e-10f)
            upward = Vec4Cross(heading, fwd);
        CVec4 sideDir = Vec4Cross(upward, heading);
        sideDir.Normalise();
        if (AISteerDot(sideDir, driver->m_wantedDir) < 0.0f)
            angle = 0.0f - angle;
        angle = angle / driver->m_steerTime;
        CVec4 angVel = driver->m_racer->m_car->m_angVel;
        float yaw = angVel.y;
        // The signs as +-1.0 by bit masking; must be one volatile union for both (as in aibehaviour.cpp).
        MATCH_VOLATILE union { float f; unsigned int u; } signBits;
        signBits.f = angle;
        signBits.u = (signBits.u & 0xbf800000) | 0x3f800000;
        float angleSign = signBits.f;
        signBits.f = yaw;
        signBits.u = (signBits.u & 0xbf800000) | 0x3f800000;
        float gain = 1.0f;
        if (angleSign != signBits.f)
            gain = kAISteerOppSign;
        driver->m_yawRateError = yaw - angle;
        // Counter-steer: gain B while the turn is too weak for the wanted angle, gain A when the car turns too much.
        float steer;
        if (yaw > 0.0f) {
            if (angle > yaw) {
                float speed = driver->m_racer->m_car->m_speed;
                steer = angle - yaw;
                steer *= speed;
                steer *= speed;
                steer *= gain;
                steer *= kAISteerGainB;
                driver->m_steerAngle = steer;
            } else {
                float speed = driver->m_racer->m_car->m_speed;
                steer = angle - yaw;
                steer *= speed;
                steer *= speed;
                steer *= gain;
                steer *= kAISteerGainA;
                driver->m_steerAngle = steer;
            }
        } else {
            if (angle > yaw) {
                float speed = driver->m_racer->m_car->m_speed;
                steer = angle - yaw;
                steer *= speed;
                steer *= speed;
                steer *= gain;
                steer *= kAISteerGainA;
                driver->m_steerAngle = steer;
            } else {
                float speed = driver->m_racer->m_car->m_speed;
                steer = angle - yaw;
                steer *= gain;
                steer *= kAISteerGainB;
                steer *= speed;
                steer *= speed;
                driver->m_steerAngle = steer;
            }
        }
        float now = driver->m_steerAngle;
        if (now > 90.0f)
            driver->m_steerAngle = 90.0f;
        if (-90.0f > driver->m_steerAngle)
            driver->m_steerAngle = -90.0f;
        driver->m_lastSteerAngle = 0.0f;
        return;
    }
    // Any other car: steers by the angle between the wanted direction and a mix of the way it moves and the way it points.
    float carShare = g_aiTuning.m_carAtAffectsSteering;
    float velocityShare = 1.0f - carShare;
    CVec4 vel = driver->m_racer->GetVelocity();
    CVec4 heading = Vec4Add(CVec4(_mm_mul_ps(vel.v, _mm_load1_ps(&velocityShare))),
                            CVec4(_mm_mul_ps(driver->m_racer->m_at.v, _mm_load1_ps(&carShare))));
    heading.Normalise();
    float dot = AISteerDot(driver->m_wantedDir, heading);
    driver->m_steerAngle = dot;
    float angle = AISteerAcos(dot) * 57.29578f;
    driver->m_steerAngle = angle;
    if (AISteerDot(driver->m_racer->m_left, driver->m_wantedDir) < 0.0f)
        driver->m_steerAngle = 0.0f - angle;
    static float s_up = kAISteerRateUp;         // 0x754B28 (function static, guard bit 1 of 0x754B2C)
    static float s_back = kAISteerRateBack;     // 0x754B24 (function static, guard bit 2)
    float delta = driver->m_steerAngle - driver->m_lastSteerAngle;          // m_lastSteerAngle must be read again at each use
    if (driver->m_lastSteerAngle > 0.0f) {
        if (delta > s_up)
            driver->m_steerAngle = driver->m_lastSteerAngle + s_up;
        if (0.0f - s_back > delta)
            driver->m_steerAngle = driver->m_lastSteerAngle - s_back;
    } else {
        if (delta > s_back)
            driver->m_steerAngle = driver->m_lastSteerAngle + s_back;
        if (0.0f - s_up > delta)
            driver->m_steerAngle = driver->m_lastSteerAngle - s_up;
    }
    driver->m_lastSteerAngle = driver->m_steerAngle;
}

// FUNCTION: 0x001724f0
// Picks the speed the driver aims for this frame (m_desiredSpeed): the road speed limited by the steering angle
// (SpeedForSteering), then by the profile's slow speed (LatestTimeSpeed, while the player it is behind crashes and its own
// car is too far off to be simulated in full), or while racing as a catch-up / speed-match value, floored at the tuned minimum
// (at 0 in road rage); finally eased down when the car turns at another rate than wanted (m_yawRateError). Before a rolling start it
// is at most 50 mph.
void CB3AIDriver::CalculateDesiredSpeed()
{
    bool useTarget = false;
    CRacer *racer = m_racer;
    if (!HasFullPhysics(m_racer)) {
        if (racer->progress.car->m_playerPlace == PLAYERPLACE_BEHIND) {
            const CRacer *player;       // without a local player this is 0 and is read all the same, as in the original
            if (g_raceState.numLocal == 0)
                player = 0;
            else
                player = &g_raceState.racerPool[racer->progress.car->m_comparedPlayer];
            if (player->progress.crashing)
                useTarget = true;
        }
    }
    float road = SpeedForSteering(((CAIPlanner *)this)->m_speedLimit);
    float speed = road;
    m_roadTargetSpeed = road;
    m_desiredSpeed = road;
    racer = m_racer;
    if (racer->progress.state == RACESTATE_ROLLING_START) {
        float cap = kr50MilesPerHour;       // 0x005A9770
        m_desiredSpeed = cap;
        m_desiredSpeed = MinF(cap, speed);
    } else if (racer->progress.kind == RACERKIND_AI && !useTarget) {
        speed = CalcSpeedMatchSpeed(speed);
        m_desiredSpeed = speed;
        racer = m_racer;
        if (!m_catchupOver && racer->progress.time > m_catchupAllowedTime)
            m_desiredSpeed = CalcCatchupSpeed(speed);
        else
            m_catchupAccel = 0.0f;
        racer = m_racer;
        if (racer->progress.attackMode != AIMODE_ROAD_RAGE)
            m_desiredSpeed = MaxF(m_desiredSpeed, g_aiTuning.m_minSpeedMps);
        else
            m_desiredSpeed = MaxF(m_desiredSpeed, 0.0f);
        useTarget = false;
    }
    if (useTarget)
        m_desiredSpeed = MinF(m_desiredSpeed, LatestTimeSpeed());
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
        entries[i].m_isAI = g_raceState.racers[i]->progress.kind == RACERKIND_AI;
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
// Builds the driver's speed profile: the earliest and the latest time from each checkpoint to the next in each lap, and the
// handicap values (m_aggression to m_difficultyType). In road rage there are no limits; a car with a record goes between the
// checkpoint's two times by the record's weights, which change over the race; any other has the times at the top and at the
// minimum speed.
void CB3AIDriver::GenerateProfile()
{
#define T7(j, i) (m_earliestTimes[j][i])
#define T8(j, i) (m_latestTimes[j][i])
#define ROAD ((const CTrackData *)g_trackDataTables[0])
    if (m_racer->progress.attackMode == AIMODE_ROAD_RAGE) {
        m_catchupEndShare = 1.0f;
        m_startAggression = 1.0f;
        m_aggressionGain = 1.0f;
        m_maxAggression = 1.0f;
        m_aggression = 1.0f;
        m_goodStart = false;
        m_difficultyType = HITSTEER_KEEPS;
        for (int i = 0; i < 8; i++)
            for (unsigned j = 0; j < ROAD->numCheckpoints; j++) {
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
            m_catchupEndShare = rec->m_catchupEnd * kHundredth;
            m_startAggression = kHundredth * rec->m_aggression;
            m_aggressionGain = rec->m_aggressionGain * kHundredth;
            m_maxAggression = rec->m_maxAggression * kHundredth;
            m_aggression = m_startAggression;
            m_difficultyType = rec->m_difficultyType;
            m_goodStart = (rec->m_flags & 1) == 1;
            int numLaps = g_session->GetNumLaps();
            if (numLaps == 0) {
                numLaps = 1;
            }
            unsigned total = ROAD->numCheckpoints * numLaps;
            for (int lap = 0; lap < numLaps; lap++) {
                for (unsigned entry = 0; entry < ROAD->numCheckpoints; entry++) {
                    unsigned weightIdx = ((ROAD->numCheckpoints * lap + entry) * 16) / total;
                    const CTrackCheckpoint *e = &ROAD->checkpoints[entry];
                    float earliestWeight = rec->m_earliestWeights[weightIdx];
                    float latestWeight = rec->m_latestWeights[weightIdx];
                    T7(entry, lap) = LerpF(e->timeB, e->timeA, earliestWeight);
                    T8(entry, lap) = LerpF(e->timeB, e->timeA, latestWeight);
                }
            }
        } else {
            g_game.IsCrashMode();
            m_catchupEndShare = 0.0f;
            m_aggressionGain = 0.1f;
            m_startAggression = 0.0f;
            m_maxAggression = 1.0f;
            m_aggression = 0.0f;
            m_difficultyType = HITSTEER_FROZEN;
            m_goodStart = false;
            for (int lap = 0; lap < 8; lap++) {
                for (unsigned entry = 0; entry < ROAD->numCheckpoints; entry++) {
                    const CTrackCheckpoint *e = &ROAD->checkpoints[entry];
                    T7(entry, lap) = e->distance / g_aiTuning.m_topSpeedMps;
                    T8(entry, lap) = e->distance / g_aiTuning.m_minSpeedMps;
                }
            }
        }
    }
#undef ROAD
#undef T7
#undef T8
}

// FUNCTION: 0x00172bc0 ?LatestTimeSpeed@CB3AIDriver@@QAEMXZ
// The speed that takes the driver to its checkpoint in the latest time wanted for this lap, corrected by how early or late it
// was at the one before; the minimum speed when there is no checkpoint.
float CB3AIDriver::LatestTimeSpeed()
{
    const CTrackData *track = (const CTrackData *)g_trackDataTables[0];
    if (track && (signed char)m_checkpoint >= 0 && (int)track->numCheckpoints) {
        int idx = Min((signed char)m_checkpoint, (int)track->numCheckpoints - 1);
        const CTrackCheckpoint *e = ((const CTrackData *)g_trackDataTables[0])->checkpoints + idx;
        if (e->distance == 0.0f)
            return g_aiTuning.m_minSpeedMps;
        int lap = g_session->GetNumLaps();
        if (lap)
            lap = Clamp(m_racer->progress.lap, 0, 7);
        float adj = ClampF(m_timeError,-krMaxTargetShift, krMaxTargetShift);
        float k = m_latestTimes[idx][lap] + adj;
        if (k < kHundredth)
            k = kHundredth;
        return ClampF(e->distance / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_minSpeedMps;
}

// FUNCTION: 0x00172d20 ?EarliestTimeSpeed@CB3AIDriver@@QAEMXZ
// Same as LatestTimeSpeed with the earliest time wanted, and the top speed when there is no checkpoint.
float CB3AIDriver::EarliestTimeSpeed()
{
    const CTrackData *track = (const CTrackData *)g_trackDataTables[0];
    if (track && (signed char)m_checkpoint >= 0 && (int)track->numCheckpoints) {
        int idx = Min((signed char)m_checkpoint, (int)track->numCheckpoints - 1);
        const CTrackCheckpoint *e = ((const CTrackData *)g_trackDataTables[0])->checkpoints + idx;
        if (e->distance == 0.0f)
            return g_aiTuning.m_topSpeedMps;
        int lap = g_session->GetNumLaps();
        if (lap)
            lap = Clamp(m_racer->progress.lap, 0, 7);
        float adj = ClampF(m_timeError,-krMaxTargetShift, krMaxTargetShift);
        float k = m_earliestTimes[idx][lap] + adj;
        if (k < kHundredth)
            k = kHundredth;
        return ClampF(e->distance / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_topSpeedMps;
}

// FUNCTION: 0x00172e80
// Speed the driver wants given the road's speed `speed` (called from CalculateDesiredSpeed 0x1724F0): slower the
// harder it steers (not in a powerslide), higher again for a corner it drifts through, never above the road speed or
// m_targetSpeed (+0xA08).
float CB3AIDriver::SpeedForSteering(float speed)
{
    float k = MaxF(0.0f, 1.0f - Abs(m_steerAngle) / g_aiTuning.m_angleWantMinSpd);
    int mode = m_racer->progress.car->m_powerslide;
    float want = (mode == POWERSLIDE_RIGHT || mode == POWERSLIDE_LEFT) ? speed : k * speed;
    float v = g_aiTuning.m_minSpeedMps + want;
    float r;
    if (((const CAIPlanner *)this)->m_takeDrifting) {
        v *= krDriftSpeedShare;
        r = MinF(v, speed);
    } else
        r = MinF(v, speed);
    return MinF(r, m_targetSpeed);
}

// FUNCTION: 0x00172fa0 ?CalcSpeedMatchSpeed@CB3AIDriver@@QAEMM@Z
// The speed the driver aims for while matching another car's pace: the target car's speed, more or less by 1 % for each metre of
// their gap. Sets the boost request (m_wantsBoost), the "ahead"
// memory (m_wasTargetAhead) and the remembered target (m_matchedRacer). The planner's m_attackMode (EAttackMode)
// says how: ATTACK_CATCH_UP is the full catch-up logic, ATTACK_MATCH_SPEED clamps to +-1 of the own speed; the other three, which
// take the target's speed or the road's, are never set.
float CB3AIDriver::CalcSpeedMatchSpeed(float speed)
{
    CAIPlanner *planner = (CAIPlanner *)this;
    if (planner->m_attackMode == ATTACK_NONE) {
        m_matchedRacer = 0;
        return speed;
    }
    float mySpeed = g_slotCars[m_racer->progress.slot].car->m_speed;
    float targetSpeed = g_slotCars[planner->m_attackTarget->progress.slot].car->m_speed;
    float gap = CarGapAhead(m_racer, planner->m_attackTarget);
    bool ahead = gap > 0.0f;
    float adj = ClampF(gap * 0.01f, -1.0f, 1.0f) * targetSpeed;
    float matched = MaxF(g_aiTuning.m_minSpeedMps, adj + targetSpeed);
    // Stay beside it: its speed, in steps of 1 m/s, and boost once it has boosted for 1.5 s.
    if (planner->m_attackMode == ATTACK_MATCH_SPEED) {
        float stepped = ClampF(matched, mySpeed - 1.0f, mySpeed + 1.0f);
        m_matchedSpeed = stepped;
        m_matchedRacer = 0;
        CRacer *matchTarget = planner->m_attackTarget;
        bool boost = false;
        if (matchTarget->progress.boostBar.m_boosting && BoostedFor(&matchTarget->progress, 1.5f)) {
            boost = true;
        }
        m_wantsBoost = boost;
        m_boostGranted = boost;
        return stepped;
    }
    if (planner->m_attackMode == ATTACK_CATCH_UP) {
        float boostMissing = BoostMissing(&m_racer->progress.boostBar);     // not used
        CRacer *me = m_racer;
        CRaceProgress *myProgress = &me->progress;
        bool undisturbed = true;        // no player has hit this car in the last second, and both are on their way
        // Must stay: contactTime is read through myProgress, numLaps through me, and the target's LapDistance below through
        // planner->m_attackTarget, not `target`.
        if (myProgress->contactTime != -1.0f && !(myProgress->time > myProgress->contactTime + 1.0f)) {
            CRacer *other = myProgress->contactRacer;
            if (other && other->progress.kind == RACERKIND_PLAYER)
                undisturbed = false;
        }
        if (planner->m_attackTarget->progress.LapFraction() == 0.0f && me->progress.numLaps > 0 && g_trackDataTables[0])
            undisturbed = false;
        float result = speed;
        CRacer *target = planner->m_attackTarget;
        if (me->progress.attackMode != AIMODE_ROAD_RAGE) {
            // A race: boost at top speed after a target ahead, slow down for one that has fallen behind.
            float myDist = myProgress->LapDistance();
            float targetDist = planner->m_attackTarget->progress.LapDistance();
            float lapGap = targetDist - myDist;
            if (m_matchedRacer == target) {
                bool done = false;
                float gapInOneSecond = targetDist + (targetSpeed + 5.0f) - (myDist + mySpeed);
                if (undisturbed && lapGap > 0.0f) {
                    result = g_aiTuning.m_topSpeedMps;
                    m_wantsBoost = true;
                    done = true;
                }
                if (!done) {
                    // Never boosts: a gap that grows past 10 m needs a target that is faster, or at most 5 m/s slower, not
                    // 30 mph slower (probably a mistake of the original).
                    if (lapGap < 10.0f && gapInOneSecond > 10.0f) {
                        if (mySpeed - targetSpeed > 13.4112f) {
                            m_wantsBoost = true;
                        }
                    }
                    float want = MaxF(targetSpeed, gapInOneSecond + mySpeed);
                    result = want;
                    if (Abs(lapGap) > g_aiTuning.m_closeTargetCarProperSpeedMatching) {
                        if (lapGap > 0.0f)
                            result = want * 2.0f;
                        else
                            result = MaxF(want * g_aiTuning.m_slowerThanPlayerDriveWhileSpeed, speed - 20.0f);
                    }
                }
            } else {
                m_wasTargetAhead = ahead;
            }
            m_matchedRacer = planner->m_attackTarget;
            m_lastSpeed = mySpeed;
            m_lastTargetSpeed = targetSpeed;
        } else {
            // Road rage: the target's own speed, and boost when it gets too far ahead.
            result = matched;
            if (m_matchedRacer == target) {
                if (m_wasTargetAhead && undisturbed) {
                    if (gap > m_aggression * g_aiTuning.m_extraDistanceFrontBoostRelativeAggression + g_aiTuning.m_farFrontBoostSpeedMatchingPlayer) {
                        result = g_aiTuning.m_topSpeedMps;
                        m_wantsBoost = true;
                    }
                }
            } else {
                m_wasTargetAhead = ahead && gap > 10.0f;
                m_matchedRacer = target;
            }
        }
        // Wanting boost gives it 2 s of it, at most every 4 s.
        if (m_wantsBoost) {
            if (m_boostGrantTime == -1.0f) {
                if (g_worldTime > m_nextGrantTime) {
                    m_boostGrantTime = g_worldTime + 2.0f;
                    m_nextGrantTime = m_boostGrantTime + 2.0f;
                }
            }
        }
        if (m_boostHeld && !m_wantsBoost) {
            m_racer->progress.car->m_boostEndedTime = g_worldTime + 1.0f;
        }
        return result;
    }
    m_matchedRacer = 0;
    if (planner->m_attackMode != ATTACK_KEEP_SPEED) {
        if (!ahead) {
            if (planner->m_attackMode != ATTACK_WHILE_BEHIND)
                goto road;
        } else {
            if (planner->m_attackMode != ATTACK_WHILE_AHEAD)
                goto road;
        }
    }
    return g_slotCars[planner->m_attackTarget->progress.slot].car->m_speed;
road:
    return speed;
}

// FUNCTION: 0x001734c0
// Rubber-band speed for the AI when it is behind its player, in a race also only while a human player is within a few places ahead
// (the slack depends on the category of the first player's car): speed + 45 m/s with full physics (m_catchupAccel is 17.9 to 35.8 then, more
// the farther the player), else the top speed + 45. Otherwise the speed unchanged. Past the share of the race in m_catchupEndShare the
// catching up ends for good (m_catchupOver).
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
    if (frac >= m_catchupEndShare && !m_catchupOver) {
        m_timeError = 0.0f;
        m_catchupOver = true;
        return speed;
    }
    CRacer *o = racer;
    CCarEntity *car;
    bool chase = false;                 // must stay a flag with one exit below
    switch (o->progress.attackMode) {
    case AIMODE_NORMAL:
        car = o->progress.car;
        if (car->m_playerPlace == PLAYERPLACE_BEHIND && HumanJustAhead(prog))
            chase = true;
        break;
    case AIMODE_ROAD_RAGE:
        car = o->progress.car;
        if (car->m_playerPlace == PLAYERPLACE_BEHIND)
            chase = true;
        break;
    }
    if (!chase)
        return speed;
    if (HasFullPhysics(m_racer)) {
        // Must stay: speed raised between the boost's load and its two steps, m_racer read again above.
        float boost = o->progress.car->m_distanceShare;  // through the owner, not `car`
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
// Chooses the speed the driver aims for (m_targetSpeed). Near a player: the top speed, or once the catching up is over
// 10 mph less than the player, but no less than the latest time asks for. Far away: what brings it to the checkpoint at the earliest time wanted, or at the latest
// when it is ahead of the player.
void CB3AIDriver::UpdateTargetSpeed()
{
    CONV_STACK_THIS();
    float latestSpeed = LatestTimeSpeed();
    float earliestSpeed = EarliestTimeSpeed();
    CRacer *racer = m_racer;
    if (HasFullPhysics(racer)) {
        if (m_catchupOver) {
            CRacer *target;
            if (g_raceState.numLocal == 0)
                target = 0;
            else
                target = &g_raceState.racerPool[m_racer->progress.car->m_comparedPlayer];
            float lim = target->progress.car->m_speed - 4.4704f;
            m_targetSpeed = MaxF(lim, latestSpeed);
        } else {
            m_targetSpeed = g_aiTuning.m_topSpeedMps;
        }
    } else {
        float wanted = earliestSpeed;
        if (m_racer->progress.car->m_playerPlace == PLAYERPLACE_AHEAD)
            wanted = latestSpeed;
        m_targetSpeed = wanted;
    }
}
