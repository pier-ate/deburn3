// CB3AIDriver: steering and target speed of a computer driver (0x1718A0-0x173790; B3AIDriver.cpp on the PS2).
// Part of ai_016.cpp until q22x (row 471 of config/xcu/row_functions.csv).
#define OWN_g_pickupState            // (b6x) config/inobject_keep.txt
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

// The file's own constants, in the game's order (row 471 of config/xcu/header_profiles.csv), these in a header of the driver.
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
#include "world/worldenv.h"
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
    return o->m_car && o->m_car->m_1550;
}

// What 0x172E80 reads of the driver's racer: the car's mode word (+0x1524) behind the car pointer (+0x2440).
struct CAISpeedCarView { char pad00[0x1524]; int m_mode; };
struct CAISpeedRacerView { char pad00[0x2440]; CAISpeedCarView *m_car; };
// The driver fields 0x172E80 reads: +0x213 flag, +0x7A0 racer, +0x9C0 steering angle, +0xA08 speed cap.
struct CAISpeedDriverView
{
    char    pad000[0x213];
    bool    m_213;
    char    pad214[0x7A0 - 0x214];
    CAISpeedRacerView *m_racer;
    char    pad7A4[0x9C0 - 0x7A4];
    float   m_9c0;
    char    pad9C4[0xA08 - 0x9C4];
    float   m_a08;
};

// The pickup-state record the target-speed functions read through g_pickupState[0] (0x73A164): +0x10 count,
// 16-byte entries from +0x24 whose first float is the road speed (0 = none).
struct CAITargetSpeedEntry { float m_speed; float m_pad[3]; };
struct CAISpeedLapRacer { char pad00[0x10E4]; int m_lap; };
// The driver fields 0x172BC0 / 0x172D20 read.
struct CAITargetSpeedDriver
{
    char    pad000[0x7A0];
    CAISpeedLapRacer *m_racer;
    char    pad7A4[0xA04 - 0x7A4];
    float   m_a04;
    char    padA08[0xA10 - 0xA08];
    signed char m_a10;
};
// g_session's vtable: slot 6 (+0x18) is read by 0x172BC0 / 0x172D20.
struct CSnapSessionSlots
{
    virtual void Slot0(); virtual void Slot1(); virtual void Slot2(); virtual void Slot3();
    virtual void Slot4(); virtual void Slot5(); virtual int Slot6();
};

// The 0x98-byte per-car record at g_pickupState[3] (+0x10/+0x50: two 16-entry blend weight tables).
struct CAIProfileRec
{
    char          pad00[0x10];
    float         m_wA[16];             // +0x10
    float         m_wB[16];             // +0x50
    unsigned char m_90, m_91, m_92, m_93, m_94;
    signed char   m_95;
    unsigned char m_96, m_97;
};
// The road speed entries from g_pickupState[0]+0x24 (16 bytes each).
struct CAIProfileEntry { float m_speed, m_a, m_b, m_c; };
// g_pickupState[0] header: +0x10 entry count, entries from +0x24.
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
    CVec4           m_30;
    CVec4           m_40;
    char            pad50[0x2440 - 0x50];
    CAIDriftCarData *m_2440;
};
struct CAIDriftDriver
{
    char            pad000[0x1F4];
    int             m_1f4;
    char            pad1F8[0x200 - 0x1F8];
    CVec4           m_200;
    char            pad210[0x788 - 0x210];
    bool            m_788;
    char            pad789[0x7A0 - 0x789];
    CAIDriftRacer  *m_racer;
    char            pad7A4[0x9C0 - 0x7A4];
    float           m_9c0;
    char            pad9C4[0xA13 - 0x9C4];
    bool            m_a13, m_a14, m_a15;
};

// What 0x1724F0 reads of the driver's racer and its car.
struct CAIDesiredCar
{
    char        pad0000[0x1550];
    bool        m_1550;                 // +0x1550
    char        pad1551[3];
    signed char m_slot;                 // +0x1554 index into the racer pool
    char        pad1555[3];
    int         m_1558;                 // +0x1558 (3 = special mode)
};
struct CAIDesiredRacer
{
    char            pad0000[0x10DC];
    float           m_time;             // +0x10DC race time
    char            pad10E0[0x134C - 0x10E0];
    int             m_state;            // +0x134C 0 = not racing
    char            pad1350[0x18FA - 0x1350];
    bool            m_18fa;             // +0x18FA
    char            pad18FB[0x1920 - 0x18FB];
    int             m_kind;             // +0x1920
    char            pad1924[0x2440 - 0x1924];
    CAIDesiredCar  *m_car;              // +0x2440
    char            pad2444[0x2450 - 0x2444];
    int             m_2450;             // +0x2450
};
extern float g_aiNoRaceSpeed;           // 0x005A9770 (.data, 0.0 at boot; set elsewhere)

// The CVec4 copy lives in a forceinline helper that calls nothing: written in Update's own body it makes Update a
// 16-class caller, which re-homes TargetSpeedA/B's EBX `this` (two levels down, through UpdateTargetSpeed) on the stack
// in the harness (esc43 rule 2 / esc44). The game realigns Update and keeps them in EBX.
static __forceinline void CopyDriverDir(CB3AIDriver *d)
{
    d->m_7b0 = *(CVec4 *)((char *)d + 0x770);
}

extern const int kiRankSlack[7];                        // 0x003A29EC (src/ai/ai_015.cpp: it lies among that file's constants)

// A human player (kind 0) holds one of the few places ahead of `prog`; the slack depends on the game mode.
static __forceinline bool HumanJustAhead(const CRaceProgress *prog)
{
    int mode = *(int *)((char *)&g_raceState.racerPool[0] + 0x1980);
    int slack = (mode != 8) ? kiRankSlack[mode] : 2;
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
    float               m_10dc;         // +0x10DC race time (CRaceProgress::time of the progress block at +0x10D0)
    char                pad10E0[0x11C0 - 0x10E0];
    float               m_11c0;         // +0x11C0
    char                pad11C4[0x11D0 - 0x11C4];
    float               m_11d0;         // +0x11D0
    float               m_11d4;         // +0x11D4
    char                pad11D8[0x11EE - 0x11D8];
    bool                m_11ee;         // +0x11EE
    char                pad11EF[0x1394 - 0x11EF];
    int                 m_1394;         // +0x1394
    char                pad1398[0x16BC - 0x1398];
    struct CSpeedMatchRacer *m_16bc;    // +0x16BC (its +0x1920 = kind)
    float               m_16c0;         // +0x16C0
    char                pad16C4[0x1920 - 0x16C4];
    int                 m_kind;         // +0x1920
    char                pad1924[0x19BC - 0x1924];
    signed char         m_slot;         // +0x19BC
    char                pad19BD[0x2440 - 0x19BD];
    struct CSpeedMatchCar *m_car;       // +0x2440
    char                pad2444[0x2450 - 0x2444];
    int                 m_2450;         // +0x2450
    CRaceProgress      *Progress() { return (CRaceProgress *)((char *)this + 0x10D0); }
};
// The racer's progress block (+0x10D0) as CalcSpeedMatchSpeed's boost test reads it.
struct CSpeedMatchProg
{
    char  pad000[0xC];
    float time;                         // +0x00C (racer +0x10DC)
    char  pad010[0xF0 - 0x10];
    float m_f0;                         // +0x0F0 (racer +0x11C0)
    char  pad0F4[0x11E - 0xF4];
    bool  m_11e;                        // +0x11E (racer +0x11EE)
    char  pad11F[0x5F0 - 0x11F];
    float m_5f0;                        // +0x5F0 (racer +0x16C0) a race time, -1 = unset
    bool  BoostedFor(float t) { return m_11e && time - m_f0 > t; }
};
struct CSpeedMatchCar
{
    char  pad00[0x1570];
    float m_1570;                       // +0x1570
};
// The block at racer+0x119C whose +0x34/+0x38 floats CalcSpeedMatchSpeed compares (the game keeps the dead
// `add eax,0x119c` of this pointer).
struct CSpeedMatchSteer
{
    char  pad00[0x34];
    float m_34;                         // +0x34 (racer +0x11D0)
    float m_38;                         // +0x38 (racer +0x11D4)
    float Diff() { return Abs(m_34 - m_38); }
};
struct CSpeedMatchDriver
{
    char               pad000[0x790];
    int                m_mode;          // +0x790 how the driver treats the car it matches (0 = none, 1..5)
    CSpeedMatchRacer  *m_target;        // +0x794 the car it is matching
    char               pad798[8];
    CSpeedMatchRacer  *m_racer;         // +0x7A0
};

// 0x00171E30 CB3AIDriver::CalculateSteerAngle (this=ESI; called from Update 0x171A10). Sets the steering angle
// m_9c0 from the angle between the wanted direction m_7b0 and the car's heading.
// - Slow powerslide (car +0x1550 set and below +0x13AC mph, or state +0x1524 1/2): the heading is the velocity
//   (+ the forward row unless m_1f8 == 1); the angle (radians) / m_9c8 against the yaw rate +0xD4 gives a
//   counter-steer m_9c0 = (angle - yawRate) * speed^2 * k, clamped to +-90, with m_9d4 = yawRate - angle, m_9cc = 0.
// - Otherwise: the heading is velocity * (1 - t) + forward * t (t = g_aiTuning "How much carAt affects
//   steering"); m_9c0 = the angle in degrees, signed by the right row, slewed against the last value m_9cc by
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
    float         m_13AC;               // +0x13AC powerslide speed limit (mph)
    char          pad13B0[0x1524 - 0x13B0];
    int           m_1524;               // +0x1524 drive state
    char          pad1528[0x1550 - 0x1528];
    bool          m_1550;               // +0x1550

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

    // Members of the racer that read m_car themselves: each expansion loads the car again, as the game does (m65x).
    __forceinline bool IsCarFlag1550() const { return m_car ? m_car->m_1550 : false; }      // 0x171880 is the game's own copy
    __forceinline bool IsInDrift() const { return m_car->m_1524 == 2 || m_car->m_1524 == 1; }
    __forceinline CVec4 GetVelocity() const { return m_car->m_vel; }
};
struct CAISteerDriver
{
    char          pad000[0x1F8];
    int           m_1f8;                // +0x1F8
    char          pad1FC[0x7A0 - 0x1FC];
    CAISteerRacer *m_racer;             // +0x7A0
    char          pad7A4[0x7B0 - 0x7A4];
    CVec4         m_7b0;                // +0x7B0 wanted direction
    char          pad7C0[0x9C0 - 0x7C0];
    float         m_9c0;                // +0x9C0 steering angle
    char          pad9C4[0x9C8 - 0x9C4];
    float         m_9c8;                // +0x9C8
    float         m_9cc;                // +0x9CC last steering angle
    float         m_9d0;                // +0x9D0
    float         m_9d4;                // +0x9D4
};
static __forceinline float AISteerDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline float AISteerLenSq(const CVec4 &a)
{
    return LengthSq(a);
}
// pi/2 - atan2(d, sqrt(1 - d^2)) with d clamped to [-1, 1] (the fpatan form of acos; the game inlines the
// maths.h helpers: maxss/minss through stack slots, sqrtss, fpatan).
static __forceinline float AISteerAcos(float d)
{
    d = ClampF(d, -1.0f, 1.0f);
    float s = Sqrt(1.0f - d * d);
    return 1.5707964f - ATan2(d, s);
}
// esc454: writable .data globals (the game reads them from .data at every use; never folded).
float kAISteerOppSign = 1.0f;                   // 0x41A508 (.data; image 1.0): the gain when angle and yaw rate differ in sign
float kAISteerGainA = 0.04f;                    // 0x41A50C (.data; image 0.04)
float kAISteerGainB = 0.01f;                    // 0x41A510 (.data; image 0.01)
// The rate limits' initialisers kAISteerRateUp / kAISteerRateBack: a const float is not a constant expression in C++, so a function
// static initialised from one gets a guard bit and a first-call store (0x754B2C), as in the game.
#include "core/startvalue.h"
extern CAITuning g_aiTuning;
extern float g_aiNoRaceSpeed;

// FUNCTION: 0x001718a0 ?Prepare@CB3AIDriver@@QAE_NXZ
// Resets the driver's steering state (this = the planner block at driver+0x1A00), then builds
// the profile and difficulty index. Returns false if the planner has no steering to start.
bool CB3AIDriver::Prepare()
{
    m_a17 = false;
    m_a12 = false;
    m_a18 = false;
    m_a19 = false;
    m_9c4 = 0.0f;
    m_9c8 = 1.0f;
    m_7b0.v = _mm_setzero_ps();
    m_9c0 = 0.0f;
    m_9cc = 0.0f;
    m_9d0 = 0.0f;
    m_9d4 = 0.0f;
    m_a13 = false;
    m_a14 = false;
    m_a15 = false;
    m_a16 = false;
    m_9e0 = 0.0f;
    m_9e4 = 0.0f;
    m_9e8 = 0.0f;
    m_9ec = 0.0f;
    m_9f0 = 0.0f;
    m_9f4 = 0.0f;
    m_difficulty = 0;
    m_9f8 = 0;
    m_a08 = 0.0f;
    m_a10 = 0xFF;
    m_a04 = 0.0f;
    m_9fc = -1.0f;
    m_a00 = -1.0f;
    m_a31 = false;
    memset(m_7c0, 0, sizeof(m_7c0));
    memset(m_8c0, 0, sizeof(m_8c0));
    m_a1c = 0;
    m_a20 = 0.0f;
    m_a24 = 0.0f;
    m_a28 = 0.0f;
    m_a2c = -1.0f;
    m_a30 = false;
    m_9d8 = 0.0f;
    m_9dc = 0.0f;
    m_a0c = -1.0f;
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
    char *self = (char *)this;
    UpdateTargetSpeed();
    ((CAIPlanner *)this)->UpdateSteering(false);
    char *car = (char *)m_racer;
    int lap = Clamp(*(int *)(car + 0x10E4), 0, 7);
    {
        slot = m_a10;
        {
            if (slot == 0xFF) {
                m_a10 = (unsigned char)((char *)(char *)m_racer)[0x245C];
            } else if (slot != (unsigned char)((char *)(char *)m_racer)[0x245C]) {
                m_a04 = 0.0f;
                if (m_9fc < 0.0f) {
                    m_9fc = *(float *)(((char *)(char *)m_racer) + 0x10DC);
                    m_a00 = *(float *)(((char *)(char *)m_racer) + 0x10DC);
                } else {
                    int s = (signed char) slot;
                    m_9fc = ((float *)(self + 0x8C0))[s * 8 + lap] + m_9fc;
                    if (*(float *)(((char *)(char *)m_racer) + 0x10DC) > m_9fc)
                        m_a04 = m_9fc - (*(float *)(((char *)(char *)m_racer) + 0x10DC));
                    m_a00 = ((float *)(self + 0x7C0))[s * 8 + lap] + m_a00;
                    if (*(float *)(((char *)(char *)m_racer) + 0x10DC) < m_a00)
                        m_a04 = m_a00 - *(float *)(((char *)(char *)m_racer) + 0x10DC);
                }
                m_a10 = ((char *)(char *)m_racer)[0x245C];
            }
        }
    }
    CopyDriverDir(this);
    m_9c8 = *(float *)(self + 0x784);
    m_7b0.Normalise();
    CalculateSteerAngle();
    CheckForDrift();
    CalculateDesiredSpeed();
    UpdateBoostGrant();
    if (m_a04 > 0.0f && m_a31)
        if (m_a31) {
            *(*(char * *)((char *)m_racer + 0x2440) + 0x1553) = 1;
        }
}

// FUNCTION: 0x00171be0 ?CheckForDrift@CB3AIDriver@@QAEXXZ
// Decides whether the AI should start a drift: mode 4 with the steering angle negative or mode 2 with it
// positive, and the target point on the matching side of the car's heading.
void CB3AIDriver::CheckForDrift()
{
    CAIDriftDriver *d = (CAIDriftDriver *)this;
    d->m_a13 = false;
    d->m_a14 = false;
    if (!d->m_788)
        return;
    float t;
    CVec4 diff;
    if (d->m_1f4 == 4 && 0.0f > d->m_9c0) {
        CAIDriftRacer *car = d->m_racer;
        d->m_a13 = true;
        d->m_a14 = false;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_200.v, car->m_40.v);
        side.v = AIDriftCross(diff.v, g_vecUp.v);
        if (car->m_30.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_2440->m_speed;
    } else if (d->m_1f4 == 2 && d->m_9c0 > 0.0f) {
        CAIDriftRacer *car = d->m_racer;
        d->m_a13 = false;
        d->m_a14 = true;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_200.v, car->m_40.v);
        side.v = AIDriftCross(g_vecUp.v, diff.v);
        if (car->m_30.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_2440->m_speed;
    } else {
        return;
    }
    // Two separate tests, each with its own store and return (one `||` test puts the "none" block first).
    if (g_aiTuning.m_timeUntilHitApexDriftingSeconds > t) {
        d->m_a15 = true;
        return;
    } else if (-g_aiTuning.m_angleDriftStarted > d->m_9c0) {
        d->m_a15 = true;
        return;
    }
none:
    d->m_a15 = false;
}

// FUNCTION: 0x00171d90
// Grants the boost the AI has been waiting for (m_a2c reached) and tracks the request flags.
void CB3AIDriver::UpdateBoostGrant()
{
    if (m_a2c != -1.0f) {
        if (m_a2c < g_worldTime)
            m_a2c = -1.0f;
        m_a18 = true;
    }
    if (m_a18) {
        char *car = (char *)m_racer;
        float amount = *(float *)(car + 0x11D0);
        ((CBoostBar *)(car + 0x119C))->Add(amount);
        m_a17 = false;
        m_a18 = false;
        m_a19 = true;
        return;
    }
    m_a19 = m_a17 != false;
    m_a17 = false;
    m_a18 = false;
}
// FUNCTION: 0x00171e30 ?CalculateSteerAngle@CB3AIDriver@@QAEXXZ
// MATCH m65x (60 -> 0 after ~3,000 forms by twelve batches), plain C++. What it took:
// 1. The slide test asks the racer (IsCarFlag1550, IsInDrift) and reads d->m_racer->m_car in place, without a car local. VC loads the car again per
//    helper and per block; ECX still holds it, so the loads are deleted, but only AFTER register choice: the racer has more uses than the car
//    (EAX / ECX as in the game) and IsInDrift's own load takes one step of the scratch ring (every EAX / ECX / EDX behind it).
// 2. Body and else arm then load the car afresh by themselves (0x171E99, 0x172276): no volatile, no pin.
// 3. h is set in BOTH arms of the switch: its store stands behind the join (`je 0x171EE0` skips only the addps).
// 4. The helpers' spelling decides the operand order of the two sums at the end by the number of symbols in front: 14 of 60 spellings give 0.
// From before, still needed: the gain and rate globals are read at every use, the four gain arms multiply one factor per statement from
// their own `sp` (one long product is reassociated, equal arms are merged) and each stores its own m_9c0 (h1a, h7a, esc454).
void CB3AIDriver::CalculateSteerAngle()
{
    CAISteerDriver *d = (CAISteerDriver *)this;
    d->m_9d4 = 0.0f;
    // A powerslide the car can still steer in: slow enough, or in drive state 1 / 2.
    if (d->m_racer->IsCarFlag1550()
        && (d->m_racer->m_car->m_13AC >= d->m_racer->m_car->GetSpeedMph() || d->m_racer->IsInDrift())) {
        CVec4 vel = d->m_racer->m_car->m_vel;
        CVec4 fwd;
        fwd.v = d->m_racer->m_car->m_matrix->row[2].v;
        CVec4 h;
        switch (d->m_1f8) {                     // `dec eax; je`: a switch, not `!= 1` (h6a)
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
        float angle = AISteerAcos(AISteerDot(d->m_7b0, h));
        CVec4 c = Vec4Cross(h, d->m_racer->m_car->m_matrix->row[0]);
        if (AISteerLenSq(c) < 2.3283064e-10f)
            c = Vec4Cross(h, fwd);
        CVec4 up = Vec4Cross(c, h);
        up.Normalise();
        if (AISteerDot(up, d->m_7b0) < 0.0f)
            angle = 0.0f - angle;
        angle = angle / d->m_9c8;
        CVec4 av = d->m_racer->m_car->m_angVel;
        float yaw = av.y;
        // The signs as +-1.0 by bit masking through one shared slot (ai_003's form, esc345/esc454).
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = angle;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sa = s.f;
        s.f = yaw;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float k = 1.0f;
        if (sa != s.f)
            k = kAISteerOppSign;
        d->m_9d4 = yaw - angle;
        // The speed is re-read through d->m_racer in every arm (the game loads it per arm). Every arm stores its own
        // result: VC merges the four stores only after counting the uses, which gives racer EDI and car EBX (h7a).
        float r;
        if (yaw > 0.0f) {
            if (angle > yaw) {
                // One statement per factor keeps the game's multiply order (one long product is reassociated: h1a).
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainB;
                d->m_9c0 = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_9c0 = r;
            }
        } else {
            if (angle > yaw) {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_9c0 = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= k;
                r *= kAISteerGainB;
                r *= sp;
                r *= sp;
                d->m_9c0 = r;
            }
        }
        float now = d->m_9c0;
        if (now > 90.0f)
            d->m_9c0 = 90.0f;
        if (-90.0f > d->m_9c0)
            d->m_9c0 = -90.0f;
        d->m_9cc = 0.0f;
        return;
    }
    float t = g_aiTuning.m_carAtAffectsSteering;
    float u = 1.0f - t;
    CVec4 vel = d->m_racer->GetVelocity();      // dword copy; t and u are splatted from their own stack slots
    CVec4 h = Vec4Add(CVec4(_mm_mul_ps(vel.v, _mm_load1_ps(&u))), CVec4(_mm_mul_ps(d->m_racer->m_at.v, _mm_load1_ps(&t))));
    h.Normalise();
    float dot = AISteerDot(d->m_7b0, h);
    d->m_9c0 = dot;
    float angle = AISteerAcos(dot) * 57.29578f;
    d->m_9c0 = angle;
    if (AISteerDot(d->m_racer->m_right, d->m_7b0) < 0.0f)
        d->m_9c0 = 0.0f - angle;
    static float s_up = kAISteerRateUp;         // 0x754B28 (function static, guard bit 1 of 0x754B2C)
    static float s_back = kAISteerRateBack;     // 0x754B24 (function static, guard bit 2)
    float delta = d->m_9c0 - d->m_9cc;          // m_9cc re-read at each use, as in the game (h1a)
    if (d->m_9cc > 0.0f) {
        if (delta > s_up)
            d->m_9c0 = d->m_9cc + s_up;
        if (0.0f - s_back > delta)
            d->m_9c0 = d->m_9cc - s_back;
    } else {
        if (delta > s_back)
            d->m_9c0 = d->m_9cc + s_back;
        if (0.0f - s_up > delta)
            d->m_9c0 = d->m_9cc - s_up;
    }
    d->m_9cc = d->m_9c0;
}

// FUNCTION: 0x001724f0
// Picks the speed the driver aims for this frame (m_9c4): the road speed limited by the steering angle
// (SpeedForSteering), then by the lane's target speed (TargetSpeedA, when the car is in the special mode and
// its slot's racer flag is set), or while racing as a catch-up / speed-match value, floored at the tuned minimum;
// finally eased down when the steering rate (m_9d4) is high. this=EAX.
void CB3AIDriver::CalculateDesiredSpeed()
{
    bool useTarget = false;
    CAIDesiredRacer *racer = (CAIDesiredRacer *)m_racer;
    if (!AIOwnerCarFlag(AIOwner(m_racer))) {
        if (racer->m_car->m_1558 == 3) {
            const CAIDesiredRacer *slot;
            if (g_raceState.numLocal == 0)
                slot = 0;
            else
                slot = (const CAIDesiredRacer *)&g_raceState.racerPool[racer->m_car->m_slot];
            if (slot->m_18fa)
                useTarget = true;
        }
    }
    float road = SpeedForSteering(*(float *)((char *)this + 0x780));
    float speed = road;
    m_9d0 = road;
    m_9c4 = road;
    racer = (CAIDesiredRacer *)m_racer;
    if (racer->m_state == 0) {
        float cap = g_aiNoRaceSpeed;
        m_9c4 = cap;
        m_9c4 = MinF(cap, speed);
    } else if (racer->m_kind == 1 && !useTarget) {
        speed = CalcSpeedMatchSpeed(speed);
        m_9c4 = speed;
        racer = (CAIDesiredRacer *)m_racer;
        if (!m_a31 && racer->m_time > m_a0c)
            m_9c4 = CalcCatchupSpeed(speed);
        else
            m_9dc = 0.0f;
        racer = (CAIDesiredRacer *)m_racer;
        if (racer->m_2450 != 1)
            m_9c4 = MaxF(m_9c4, g_aiTuning.m_minSpeedMps);
        else
            m_9c4 = MaxF(m_9c4, 0.0f);
        useTarget = false;
    }
    if (useTarget)
        m_9c4 = MinF(m_9c4, TargetSpeedA());
    if (Abs(m_9d4) > 1.0f) {
        float k = ClampF(Abs(m_9d4) * 0.125f, 0.0f, 1.0f);
        m_9c4 = (1.0f - k) * m_9c4;
    }
}

// FUNCTION: 0x00172780
// qsort comparator: entries with the flag clear sort after those with it set, then by m_4, m_0.
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b)
{
    if (a->m_8 == b->m_8) {
        int x = a->m_4;
        int y = b->m_4;
        if (x == y) {
            x = a->m_0;
            y = b->m_0;
        }
        return x - y;
    }
    return a->m_8 ? -1 : 1;
}

// FUNCTION: 0x001727c0 ?CalcDifficultyIndex@CB3AIDriver@@QAEHXZ
// Ranks the racers (human-controlled first, then by m_4) and returns this car's place.
// numRacers is re-read, not cached in a local: the CSE temporary gets EDI, a declared local got ESI.
int CB3AIDriver::CalcDifficultyIndex()
{
    CAISortEntry entries[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        unsigned v = 0;
        if (i < g_pickupState[7])
            v = ((unsigned char *)g_pickupState[3])[0x97 + i * 0x98];
        entries[i].m_4 = v;
        entries[i].m_0 = i;
        entries[i].m_8 = *(int *)((char *)g_raceState.racers[i] + 0x1920) == 1;
    }
    qsort(entries, g_raceState.numRacers, sizeof(CAISortEntry), (int (*)(const void *, const void *))CompareSortEntries);
    int idx;
    for (idx = 0; idx < g_raceState.numRacers; idx++) {
        if (entries[idx].m_0 == *((signed char *)m_racer + 0x19BC))
            return idx;
    }
    return 0;
}

// FUNCTION: 0x00172870 ?GenerateProfile@CB3AIDriver@@QAEXXZ
// (esc247: matched once the driver escapes &g_session; unescaped, LTCG hoisted the g_session load above the
// m_9f4/m_a12 stores.)
// Builds the driver's speed profile: the 8 x entry-count tables at +0x7C0 / +0x8C0 (index j * 8 + i) and
// the handicap values at +0x9E0..+0x9F8 (this=EAX). Free-for-all uses fixed values, a car with a
// record blends its two weight tables over the road entries, otherwise the road speed is scaled by the
// top / minimum speed.
void CB3AIDriver::GenerateProfile()
{
#define T7(j, i) (((float *)m_7c0)[(j) * 8 + (i)])
#define T8(j, i) (((float *)m_8c0)[(j) * 8 + (i)])
#define ROAD ((CAIProfileRoad *)g_pickupState[0])
    if (*(int *)((char *)m_racer + 0x2450) == 1) {
        m_9e8 = 1.0f;
        m_9ec = 1.0f;
        m_9f0 = 1.0f;
        m_9f4 = 1.0f;
        m_9e0 = 1.0f;
        m_a12 = false;
        m_9f8 = 2;
        for (int i = 0; i < 8; i++)
            for (unsigned j = 0; j < ROAD->m_count; j++) {
                T7(j, i) = 0.0f;
                T8(j, i) = 100000.0f;
            }
        return;
    }
    if (g_pickupState[0]) {
        int slot;
        if (g_pickupState[3] != 0 && (slot = *(signed char *)((char *)m_racer + 0x19BC)) < g_pickupState[7]) {
            const CAIProfileRec *rec = (const CAIProfileRec *)g_pickupState[3] + slot;
            m_9e4 = rec->m_97 * g_k3A7ED8;
            m_9e8 = rec->m_93 * g_k3A7ED8;
            m_9ec = g_k3A7ED8 * rec->m_90;
            m_9f0 = rec->m_92 * g_k3A7ED8;
            m_9f4 = rec->m_91 * g_k3A7ED8;
            m_9e0 = m_9ec;
            m_9f8 = rec->m_95;
            m_a12 = (rec->m_96 & 1) == 1;
            int laneCount = ((CSnapSessionSlots *)g_session)->Slot6();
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
            g_game.IsShowingReplay();
            m_9e8 = 0.0f;
            m_9f0 = 0.1f;
            m_9ec = 0.0f;
            m_9f4 = 1.0f;
            m_9e0 = 0.0f;
            m_9f8 = 1;
            m_a12 = false;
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
// Speed the driver wants from the pickup-state record for its lane (this=EBX, result XMM0); falls back to
// the minimum speed when there is no road speed. Table of per-lap float offsets at +0x8C0 (8 per entry).
float CB3AIDriver::TargetSpeedA()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    char *rec = (char *)g_pickupState[0];
    if (rec && d->m_a10 >= 0 && *(int *)(rec + 0x10)) {
        int idx = Min(d->m_a10, *(int *)(rec + 0x10) - 1);
        const CAITargetSpeedEntry *e = (const CAITargetSpeedEntry *)((char *)g_pickupState[0] + 0x24) + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_minSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->Slot6();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_a04, -krMaxTargetShift, krMaxTargetShift);
        float k = *(const float *)((const char *)this + (lap + idx * 8 + 0x230) * 4) + adj;
        if (k < g_k3A7ED8)
            k = g_k3A7ED8;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_minSpeedMps;
}

// FUNCTION: 0x00172d20 ?TargetSpeedB@CB3AIDriver@@QAEMXZ
// Same as TargetSpeedA with the per-lap table at +0x7C0 and the top speed as the fallback.
float CB3AIDriver::TargetSpeedB()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    char *rec = (char *)g_pickupState[0];
    if (rec && d->m_a10 >= 0 && *(int *)(rec + 0x10)) {
        int idx = Min(d->m_a10, *(int *)(rec + 0x10) - 1);
        const CAITargetSpeedEntry *e = (const CAITargetSpeedEntry *)((char *)g_pickupState[0] + 0x24) + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_topSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->Slot6();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_a04, -krMaxTargetShift, krMaxTargetShift);
        float k = *(const float *)((const char *)this + (lap + idx * 8 + 0x1F0) * 4) + adj;
        if (k < g_k3A7ED8)
            k = g_k3A7ED8;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_topSpeedMps;
}

// FUNCTION: 0x00172e80
// Speed the driver wants given the road's speed `speed` (called from CalculateDesiredSpeed 0x1724F0): slower the
// harder it steers, never above the road speed or the cap at +0xA08. this=EAX, speed on the stack (ret 4).
float CB3AIDriver::SpeedForSteering(float speed)
{
    const CAISpeedDriverView *d = (const CAISpeedDriverView *)this;
    float k = MaxF(0.0f, 1.0f - Abs(d->m_9c0) / g_aiTuning.m_angleWantMinSpd);
    int mode = d->m_racer->m_car->m_mode;
    float want = (mode == 2 || mode == 1) ? speed : k * speed;
    float v = g_aiTuning.m_minSpeedMps + want;
    float r;
    if (d->m_213) {
        v *= krBoostSpeedShare;
        r = MinF(v, speed);
    } else
        r = MinF(v, speed);
    return MinF(r, d->m_a08);
}

// FUNCTION: 0x00172fa0 ?CalcSpeedMatchSpeed@CB3AIDriver@@QAEMM@Z (f2b MATCH: numLaps read as `me->m_1394` (the game's [ebx+0x1394]) AND the target's LapDistance through a `d->m_target` re-read instead of `t`: with one use fewer the target web (EBP, shared with the zero) ranks below me (EBX) again; `me->m_1394` alone: 25. Before: 1 (w16a 15 -> 1:the me/mp home swap was a use-count difference, tools/regwebs.py: the game's &me->progress web (EDI) must outrank me (EBX), so the two progress fields +0x5F0 (racer +0x16C0) and numLaps (racer +0x1394) are read through mp; left: `mov eax,[ebx+0x1394]` in the game vs `[edi+0x2c4]` here; with m_1394 through me (16c0 through mp) mp is right but me and the zero/target register swap EBX/EBP: 25; both through me: 15; mixed 16c0 reads are two loads: 55/65; re-reads of d->m_racer are CSE'd and move nothing). esc259: 199 -> 15 with ddc's body (0.01f literal, ClampF(..) * speedB, CSpeedMatchSteer::Diff for the dead add eax,0x119c, CSpeedMatchProg::BoostedFor, combined && tests, goto tail); left only me EBX vs &me->progress EDI swapped (tried: mp via Progress(), mp after flag, mp first, mp from d->m_racer, limit local, split declarations: all 15); earlier: all ops/branches match (284 vs 284 insns, only the dead fabs, constants and register homes differ); the game keeps a zero constant in XMM5 (xorps at entry) and EBP (live into mode 4 until the target is loaded there), me=EBX, &me.progress=EDI, target=EBP, ours uses EBX for zero, EDI for me and a register for &target.progress, loads 0.0/0.01 etc. from memory; the game also has a dead `add eax,0x119c` before the Abs; the m_a30 = ahead && gap>10 tail is sete/xor in ours vs the game's shared al=1 / xor eax,eax with the hoisted EAX=1; tried: cached racer locals vs reloads, progress pointer local, dead Abs, real LapFraction body in the harness; permuter candidate)
// The speed the driver aims for while matching another car's pace (this=ESI, road speed on the stack, ret 4):
// the target car's speed adjusted by their gap, the lap distances and the tuned thresholds. Sets the boost
// request (m_a17), the "ahead" memory (m_a30) and the remembered target (m_a1c). Modes 1/2/3 simply follow the
// target's speed or the road speed, mode 4 is the full catch-up logic, mode 5 clamps to +-1 of the own speed.
float CB3AIDriver::CalcSpeedMatchSpeed(float speed)
{
    CSpeedMatchDriver *d = (CSpeedMatchDriver *) this;
    if (d->m_mode == 0) {
        m_a1c = 0;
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
        m_9d8 = r;
        m_a1c = 0;
        CSpeedMatchRacer *t_0 = d->m_target;
        bool boost = false;
        if (t_0->m_11ee && ((CSpeedMatchProg *) t_0->Progress())->BoostedFor(1.5f)) {
            boost = true;
        }
        m_a17 = boost;
        m_a18 = boost;
        return r;
    }
    if (d->m_mode == 4) {
        float steerDiff = ((CSpeedMatchSteer *)((char *) d->m_racer + 0x119C))->Diff();
        CSpeedMatchRacer *me = d->m_racer;
        CRaceProgress *mp = &((CRacer *) me)->progress;
        bool flag = true;
        // w16a: +0x16C0 is read through the progress pointer (mp +0x5F0): that gives mp more uses than me,
        // so mp takes EDI and me EBX as in the game (through `me` they come out swapped). numLaps is read
        // through me (racer +0x1394) as the game does; me then keeps EBX over the target (EBP) only while
        // the target's LapDistance below re-reads d->m_target instead of using `t` (f2b).
        if (((CSpeedMatchProg *) mp)->m_5f0 != -1.0f && !(mp->time > ((CSpeedMatchProg *) mp)->m_5f0 + 1.0f)) {
            CSpeedMatchRacer *other = *(CSpeedMatchRacer * *)((char *) mp + 0x5EC);
            if (other && other->m_kind == 0)
                flag = false;
        }
        if (d->m_target->Progress()->LapFraction() == 0.0f && me->m_1394 > 0 && g_pickupState[0])
            flag = false;
        float result = speed;
        CSpeedMatchRacer *t = d->m_target;
        if (me->m_2450 != 1) {
            float myDist = mp->LapDistance();
            float tDist = d->m_target->Progress()->LapDistance();
            float dd = tDist - myDist;
            if (m_a1c == (int) t) {
                bool done = false;
                float pred = tDist + (speedB + 5.0f) - (myDist + speedA);
                if (flag && dd > 0.0f) {
                    result = g_aiTuning.m_topSpeedMps;
                    m_a17 = true;
                    done = true;
                }
                if (!done) {
                    if (dd < 10.0f && pred > 10.0f) {
                        if (speedA - speedB > 13.4112f) {
                            m_a17 = true;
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
                m_a30 = ahead;
            }
            m_a1c = (int) d->m_target;
            m_a20 = speedA;
            m_a24 = speedB;
        } else {
            result = matched;
            if (m_a1c == (int) t) {
                if (m_a30 && flag) {
                    if (gap > m_9e0 * g_aiTuning.m_extraDistanceFrontBoostRelativeAggression + g_aiTuning.m_farFrontBoostSpeedMatchingPlayer) {
                        result = g_aiTuning.m_topSpeedMps;
                        m_a17 = true;
                    }
                }
            } else {
                m_a30 = ahead && gap > 10.0f;
                m_a1c = (int) t;
            }
        }
        if (m_a17) {
            if (m_a2c == -1.0f) {
                if (g_worldTime > m_a28) {
                    m_a2c = g_worldTime + 2.0f;
                    m_a28 = m_a2c + 2.0f;
                }
            }
        }
        if (m_a19 && !m_a17) {
            d->m_racer->m_car->m_1570 = g_worldTime + 1.0f;
        }
        return result;
    }
    m_a1c = 0;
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

// FUNCTION: 0x001734c0 (MATCH h2a 24 -> 0: one `return speed` for both arms with speed raised between the boost's load and its two steps (5), the boost read through o->m_car instead of the `car` local (permuter, 0). Before: h1a 76 -> 24: a `chase` flag set in the switch arms and one `return speed` after it puts the shared exit where the game has it (goto forms and early returns all 76); left: the racer / car spill slots swapped and so the ECX/EDI/EBX reload order, and `speed + 45` computed between the load and the mulss of the boost; no effect: speed += 45 first, boost in steps, declaration orders, no owner local; f12a 139 -> 76: (1) `frac = 0.0f` in the else arm of the lap test instead of an initialiser (the initialiser took XMM0 before the compare: -1.0 is XMM0 and lapStart XMM1 now, 122); (2) the tail tests `AIOwner(m_racer)`, the member read again, not the `racer` local: the re-read is kept as the game's top-of-function racer spill + `mov edi,[slot]; mov eax,[edi+0x2440]` in the tail instead of being merged with the case's car (76); the rank loop is a TU-local forceinline HumanJustAhead (same code as the goto form). Left: racer/car slots swapped (game car 0xc, racer 0x10; declaring car first changes nothing), block layout (the game puts the shared `return speed` after the rank loop and case 1 is `jne ret; jmp found`, ours puts it after case 1 with `je found`), and the tail's speed+45 scheduled before the boost. Tried: `if (Human..) break; return speed;` 76 (same code), a `bool chase` set per case with one `if (!chase) return speed;` 77 (sete/test). Older: branch structure, ops and callee set-up match; the game keeps -1.0 in XMM0 / lapStart in XMM1 (no movaps copy), the count in ESI and the racer in EDI spilled to [esp+0x10] with a sub esp,8 frame, and re-reads racer+0x2440 in the tail (reloading racer and car from slots); ours has the count in EDI, racer in ESI, a push ecx frame and CSEs the second car load; tried: lapStart/numLaps locals, LapDistance()-ls form, nested ifs; permuter candidate; esc541 148 -> 139: a per-case `car` local (sub esp,8 frame, the boost reads the case's car), `(mode != 8) ? table : 2` (table load first) and the boost product as a named local (`x*k + k` was folded to `(x+1)*k`); left: ours hoists the two case loads of o->m_car above the switch and CSEs the tail's AIOwner(racer)->m_car with car (the game reloads both; a second view type for the case loads changed nothing), and duplicates case 1's return)
// Rubber-band speed for the AI: speed + 45 when a human player is within a few places ahead (the
// slack depends on the game mode; m_9dc gets the boost scale then), otherwise the speed unchanged.
// A driver past its lap-fraction trigger (m_9e8) resets its catch-up latch (m_a04/m_a31) instead.
float CB3AIDriver::CalcCatchupSpeed(float speed)
{
    CONV_STACK_THIS();
    CRacer *racer = m_racer;
    CRaceProgress *prog = &racer->progress;
    m_9dc = 0.0f;
    float frac;
    if (prog->lapStart != -1.0f && prog->numLaps > 0)
        frac = prog->LapProgress() / RaceLength(prog->numLaps);
    else
        frac = 0.0f;
    if (frac >= m_9e8 && !m_a31) {
        m_a04 = 0.0f;
        m_a31 = true;
        return speed;
    }
    CAIOwner *o = AIOwner(racer);
    CCarEntity *car;
    bool chase = false;                 // one flag set in the arms, one exit: the game's shared `return speed` after the rank loop (h1a)
    switch (o->m_2450) {
    case 0:
        car = o->m_car;
        if (*(int *)((char *)car + 0x1558) == 3 && HumanJustAhead(prog))
            chase = true;
        break;
    case 1:
        car = o->m_car;
        if (*(int *)((char *)car + 0x1558) == 3)
            chase = true;
        break;
    }
    if (!chase)
        return speed;
    if (AIOwnerCarFlag(AIOwner(m_racer))) {
        // one return for both arms, speed raised between the boost's load and its two steps (h2a: 24 -> 5)
        float boost = *(float *)((char *)o->m_car + 0x155C);    // through the owner, not `car` (spill slots: 5 -> 0)
        speed = speed + krChaseSpeed;
        boost *= 17.8816f;
        boost += 17.8816f;
        m_9dc = boost;
    } else {
        speed = g_aiTuning.m_topSpeedMps + krChaseSpeed;
    }
    return speed;
}

// FUNCTION: 0x00173690
// Chooses the speed the driver aims for (+0xA08). Fields without a name yet are read through offsets:
// car+0x1554 slot of the human the car follows, car+0x1558 state, driver+0xA31 "rubber band" flag.
void CB3AIDriver::UpdateTargetSpeed()
{
    CONV_STACK_THIS();
    char *self = (char *)this;
    float a = TargetSpeedA();
    float b = TargetSpeedB();
    CAIOwner *o = AIOwner(m_racer);
    if (AIOwnerCarFlag(o)) {
        if (self[0xA31]) {
            CRacer *target;
            if (g_raceState.numLocal == 0)
                target = 0;
            else
                target = &g_raceState.racerPool[*((signed char *)((CAIDriver *)m_racer)->m_car + 0x1554)];
            float lim = AIOwner(target)->m_car->m_speed - 4.4704f;
            *(float *)(self + 0xA08) = MaxF(lim, a);
        } else {
            *(float *)(self + 0xA08) = g_aiTuning.m_topSpeedMps;
        }
    } else {
        float r = b;
        if (*(int *)((char *)AIOwner(m_racer)->m_car + 0x1558) == 2)
            r = a;
        *(float *)(self + 0xA08) = r;
    }
}
