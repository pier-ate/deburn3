// The AI-driven cars (0x104840-0x1064B0): steering and pedals from what the AI driver wants, the revving on the start
// line, and which cars are simulated in full (those near a local player). The first three functions are not vehicle code:
// two of the voice chat and one of the text files.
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
#include "core/consts/movetime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krFullLevel = 1.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <float.h>
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/vtcar.h"
#include "debug/entitymgr.h"
#include "vehicle/slottables.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "ai/aidriver.h"
#include "audio/sound3d.h"
#include "ai/aituning.h"
#include "score/boostbar.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclemodel.h"
#include "core/random.h"
#include "core/conv.h"
#include "fx/fxtypes.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krFullTimer        = 1.0f;
const float krEaseSlope        = 2.0f;
const float krLowThrottle      = 0.5f;
const float krFullThrottle     = 1.0f;
const float krBrakeRampTime    = 2.0f;
const float krNearRangeLongSq  = 19600.0f;
const float krNearRangeShortSq = 15625.0f;
const float krNearRangeInnerSq = 1600.0f;

const float krSlideSpeed = 30.0f * krMphToMps;                          // 0x005A39EC 13.4112 30 mph
const float krBrakeSlowing = 5.0f * krMphToMps;                         // 0x005A3A20 2.2352 5 mph
const float krBigMinSpeed = 30.0f * krMphToMps;                         // 0x005A3A10 13.4112 30 mph
const float krBehindLongSq = krNearRangeLongSq;                         // 0x005A39E0 19600
const float krFollowCloseSq = krNearRangeShortSq;                       // 0x005A39FC 15625
const float krRearInnerSq = krNearRangeInnerSq;                         // 0x005A3A04 1600

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants363(float r) { return r * krFullLevel + r * krFullTimer; }

// What 0x104CA0 reads of the car beyond CCarFields: a timestamp at +0x1570 (-1 = unset).
struct CCarTimer
{
    char  pad00[0x1570];
    float m_1570;
};

#include "core/maths.h"
#include "traffic/carview.h"
#include "vehicle/raceresults.h"

#include "vehicle/entitytable.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtAICar
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x00104770
void CNetComms::SetVoicePort(int port)
{
    if (m_voip != 0)
        VoipControl(m_voip, VOIP_CTRL_PORT, port);
}

// FUNCTION: 0x00104790
void CNetComms::ForEachTalker(TalkerCb cb, void *user)
{
    if (m_voip == 0)
        return;
    for (int i = 0; i < m_numVoicePeers; i++) {
        if (m_voicePeers[i].playerId >= 0) {
            unsigned char r = (unsigned char)VoipRemote(m_voip, m_voicePeers[i].connId);
            char talking = (r >> 1) & 1;
            if (!cb(m_voicePeers[i].playerId, talking, user))
                return;
        }
    }
}

// Skips the "%}" header marker of a text block and cuts the block at the next "%{".
// FUNCTION: 0x00104800
char *SkipBlockHeader(char *text)
{
    char *start = strstr(text, "%}") + 2;
    if (*start == '\n')
        start++;
    char *end = strstr(start, "%{");
    if (end)
        *end = '\0';
    return start;
}

// FUNCTION: 0x00104840
// An inline function of include/vehicle/playercar.h.
HEADER_INLINE(void __fastcall ClearContactState(int, CPlayerCar *car))

// One 0x1C-byte slot record at 0x478950 as 0x104890 sees it: a value eased towards/away from a
// target over a duration (the CSlotRecord of slottables.h, named by use).
struct CSlotEase
{
    float m_out;                        // +0x00 eased output
    float m_cur;                        // +0x04 time left in the current ease
    float m_a;                          // +0x08 target
    float m_dur;                        // +0x0C ease-in duration
    float m_b;                          // +0x10 reset value / ease-out duration
    float m_timer;                      // +0x14 hold timer
    char  m_on;                         // +0x18
};

// FUNCTION: 0x00104890
// Steps one slot ease: counts the hold timer down, then eases m_out in towards m_a with a smoothstep
// over m_dur while m_on is set (switching to the ease-out when the time runs out), or linearly back
// towards 0 over m_b otherwise.
__declspec(noinline) void StepRevEase(CSlotEase *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f) {
            float t = 1.0f - s->m_cur / s->m_dur;
            float k;
            if (0.0f > t)
                k = 0.0f;
            else if (t >= 1.0f)
                k = 1.0f;
            else
                // A smoothstep. The first t must be computed again from the fields.
                k = (1.0f - s->m_cur / s->m_dur) * (3.0f - t * krEaseSlope) * t;
            s->m_out = k * s->m_a;
            s->m_cur -= g_frameTime;
        } else {
            s->m_on = 0;
            s->m_cur = s->m_b;
            s->m_out = s->m_a;
        }
    } else if (s->m_cur > 0.0f) {
        float b = s->m_a;
        s->m_out = (1.0f - s->m_cur / s->m_b) * (0.0f - b) + b;
        s->m_cur -= g_frameTime;
    }
}

// The car's racer-slot state at +0x1550 (flags, timers and the racer it follows).
struct CCarSlotState
{
    char   pad0000[0x1550];
    bool   m_fullPhysics;                      // +0x1550
    bool   m_lastFullPhysics;                      // +0x1551
    bool   m_brakingHard;                      // +0x1552
    bool   m_1553;                      // +0x1553
    bool   m_1554;                      // +0x1554
    char   pad1555[3];
    int    m_playerPlace;                      // +0x1558
    float  m_distanceShare;                      // +0x155C
    float  m_playerDistSq0;                      // +0x1560
    float  m_playerDistSq1;                      // +0x1564
    void  *m_racer;                     // +0x1568
    float  m_156C;                      // +0x156C
    float  m_1570;                      // +0x1570
    float  m_pedalRampEnd;                      // +0x1574
    float  m_stuckTime;                      // +0x1578
    float  m_reverseTime;                      // +0x157C
};

// FUNCTION: 0x001049a0
// The base virtual slot 6 (InitRacerSlot's base): ties the car to its racer and clears its AI state and the racer's
// start-line revving. Returns true.
bool CVehicle::InitRacerSlotBase(void *racer)
{
    CCarSlotState *s = (CCarSlotState *)this;
    ((CCarSlot9Base *)this)->CCarSlot9Base::PrepareCar((CPlayerInput *)racer);   // 0x11A8F0: the base's slot 6
    s->m_distanceShare = 0.0f;
    s->m_playerDistSq0 = FLT_MAX;
    s->m_playerDistSq1 = FLT_MAX;
    s->m_racer = racer;
    s->m_156C = 0.0f;
    s->m_1570 = -1.0f;
    s->m_pedalRampEnd = -1.0f;
    s->m_reverseTime = -1.0f;
    s->m_stuckTime = -1.0f;
    s->m_brakingHard = false;
    s->m_1553 = false;
    s->m_playerPlace = 0;
    s->m_1554 = false;
    s->m_fullPhysics = true;
    s->m_lastFullPhysics = true;
    g_slotRand.b = 0xDEADF00D;
    g_slotRand.a = 0x21520FF2;
    signed char *slot = (signed char *)racer + 0x19BC;
    CSlotRecord *r = &g_slotRec[*slot];
    r->m_timeLeft = 0.0f;
    r->m_easingIn = 0;
    g_slotFlagB[*slot] = 0;
    g_slotFlagA[*slot] = 0;
    g_slotValue[*slot] = 0.0f;
    return true;
}

// The racer record as 0x104D30 and 0x106290 read it (beyond CPlayerRacer).
struct CRacerRoute { char pad00[4]; struct CRouteTable *table; };
struct CRouteTable { char pad00[8]; unsigned char *entries; };
struct CRacerLink
{
    char          pad0000[0x134C];
    int           m_raceState;               // +0x134C
    char          pad1350[0x16D8 - 0x1350];
    int           m_16D8;               // +0x16D8 (2 = replay-capable mode)
    char          pad16DC[0x179C - 0x16DC];
    int           m_driveStage;               // +0x179C
    char          pad17A0[0x18C4 - 0x17A0];
    CRacerRoute  *m_route;              // +0x18C4
    unsigned short m_routeIndex;        // +0x18C8
    char          pad18CA[0x19A8 - 0x18CA];
    bool          m_active;               // +0x19A8
};
// The driver object at +0x1568 of the car (beyond CB3AICar's declared members).
struct CDriverView
{
    char  pad0000[0x1BF8];
    int   m_cornerStage;                       // +0x1BF8
    int   m_cornerKind;                       // +0x1BFC
    char  pad1C00[0x23D0 - 0x1C00];
    float m_roadTargetSpeed;                       // +0x23D0
};
struct CCarExtra { char pad[0x1438]; float m_fullSteerTime; };   // +0x1438

// What 0x104A90 reads of the car and of the driver object at +0x1568.
struct CCarBlendView
{
    char  pad0000[0x210];
    char  m_crashed;                        // +0x210
    char  pad211[0x148C - 0x211];
    float m_torqueKnee1;                       // +0x148C
    float m_torqueKnee2;                       // +0x1490
    char  pad1494[0x149C - 0x1494];
    float m_engineSpeed;                       // +0x149C
};
struct CDriverBlendView
{
    char  pad0000[0x2188];
    char  m_wantsDrift;                       // +0x2188
    char  pad2189[0x2190 - 0x2189];
    int   m_2190;                       // +0x2190 (5 = re-aim along the car)
    char  pad2194[0x23DC - 0x2194];
    float m_catchupAccel;                       // +0x23DC
};
struct CRacerSlotView { char pad0000[0x19BC]; signed char m_slot; };   // +0x19BC local slot

#pragma inline_depth(0)                 // must call IsNearZero (0x19FB0, 0x3B060) and the CVec4 operators (0x115C0, 0x116A0, 0x11640)
// FUNCTION: 0x00104a90
// Virtual slot 0 of the shared car interface: per-frame update of an AI car: how near it is to the players, then before
// the start the engine note, or during the race the speed-up the driver asks for, then the physics (if the car is
// simulated in full).
void CAICarSlots::Update(int arg)
{
    CPlayerCar *car = (CPlayerCar *)this;
    CCarSlotState *s = (CCarSlotState *)this;
    CCarBlendView *b = (CCarBlendView *)this;
    car->UpdateDetailLevel();
    car->UpdatePlayerPlace();
    if (!s->m_fullPhysics) {
        car->m_flags1353 |= 0x1b;
        int unused;
        ClearContactState(unused, car);
    }
    if (((CRacerLink *)car->m_racer)->m_raceState == 0) {
        // Must call CVehicle's own members here and at SetVelocityRatios below, not the ones of playercar.h.
        ((CVehicle *)g_slotCars[((CRacerSlotView *)car->m_racer)->m_slot].car)->SetForwardSpeed(kr50MilesPerHour);
        float pulse = g_worldTime * 0.16666667f + 0.75f;
        float blend = (b->m_torqueKnee1 * 1.25f + b->m_torqueKnee2) * 0.35f;
        b->m_engineSpeed = blend * pulse;
        car->m_throttle = 1.0f;
        car->m_pedal = 1.0f;
    } else if (s->m_fullPhysics) {
        if (!b->m_crashed) {
            CDriverBlendView *d = (CDriverBlendView *)s->m_racer;
            if (d->m_2190 == 5) {
                car->SetSpeedAlongRoad();
            } else if (d->m_wantsDrift && !IsNearZero(d->m_catchupAccel)) {
                CVec4 v;
                v.v = ((CVec4 *)&car->m_velocityX)->v;
                CVec4 dir;
                dir.v = v.v;
                if (IsNearZero(dir))
                    dir = car->m_matrix->row[2];
                else
                    dir.Normalise();
                dir *= ((CDriverBlendView *)s->m_racer)->m_catchupAccel * g_frameTime;
                v.v = _mm_add_ps(v.v, dir.v);
                ((CVehicle *)this)->SetVelocityRatios(v);
            }
        }
    }
    if (s->m_fullPhysics)
        ((CCarSlot9Base *)this)->CCarSlot9Base::StepPhysics(arg);    // 0x11BE50: the base's slot 0
    s->m_lastFullPhysics = s->m_fullPhysics;
}
#pragma inline_depth()

// FUNCTION: 0x00104c70
void CVehicle::ReleaseTuning()
{
    g_tuningBank.Release(m_tuning);
    m_tuning = 0;
}

// FUNCTION: 0x00104ca0
// Slows the car down with pedal force v: the brake in a forward gear, the throttle in reverse, nothing in neutral.
void CPlayerCar::Brake(float v)
{
    CCarTimer *t = (CCarTimer *)this;
    if (t->m_1570 != -1.0f && t->m_1570 <= g_worldTime)
        t->m_1570 = -1.0f;
    if (m_gear == -1) {
        m_brake = 0.0f;
        m_throttle = v;
        m_pedal = 0.0f;
    } else if (m_gear != 0) {
        m_brake = v;
        m_throttle = 0.0f;
        m_pedal = 0.0f;
    }
}

// FUNCTION: 0x00104d30
// Virtual slot 9: sets the AI car's steering and pedals for this frame, by the racer's state and mode.
void CAICarSlots::Controls()
{
    CPlayerCar *car = (CPlayerCar *)this;
    CCarSlotState *s = (CCarSlotState *)this;
    s->m_brakingHard = false;
    bool replay = ((CRacerLink *)car->m_racer)->m_16D8 == 2 && g_game.IsCrashMode();
    if (((CRacerLink *)car->m_racer)->m_active && !replay) {
        if (((CRacerLink *)car->m_racer)->m_raceState == 0)
            car->FollowSpeed();
        else if (((CRacerLink *)car->m_racer)->m_driveStage == 1)
            car->GetRacingDrivingControls();
        else
            CPlayerCar::GetPreRaceDrivingControls(car);
        if (g_k3A69C4 > car->m_BC)
            car->m_steer = 0.0f;
        ((CCarExtra *)this)->m_fullSteerTime = 0.0f;
    } else {
        car->m_pedal = 0.0f;
        car->m_throttle = 0.0f;
        car->m_steer = 0.0f;
    }
    if (((CRacerLink *)car->m_racer)->m_raceState != 0) {
        car->m_throttle = car->m_pedal * car->m_accelMultiplier;
        if (car->m_throttle > krFullThrottle)
            car->m_throttle = krFullThrottle;
    }
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();     // 0x11ECF0: the base's slot 9
}

// The AI car's virtual functions, written out (vehicle/cartables.h).
extern const SRaceCarTable g_vtAICar = {                                            // 0x003B1240
    CAR_SLOT(CAICarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0), CAR_SLOT(CVehicle::InitRacerSlotBase),
    CAR_SLOT(SCarNoSlot::None), CAR_SLOT(CCarView::DoCrashBreaker), CAR_SLOT(CAICarSlots::Controls) };

// The racer's timing/slot fields 0x104E20 reads.
struct CRacerCheckView
{
    char  pad0000[0x1350];
    float m_1350;                       // +0x1350 end time of the current window (negative = unset)
    char  pad1354[0x19BC - 0x1354];
    signed char m_slot;                 // +0x19BC local slot
    char  pad19BD[0x2412 - 0x19BD];
    char  m_goodStart;                       // +0x2412
};

static __forceinline bool SlotIsIdle(const CSlotEase *ease)
{
    return 0.0f >= ease->m_cur && !ease->m_on;
}

// Starts a slot ease: in to `target` over `in` seconds, held, then back out over `out`.
// The hold timer must be set through a pointer.
static __forceinline void StartSlotEase(CSlotEase *ease, float target, float in, float out, float hold)
{
    ease->m_a = target;
    ease->m_dur = in;
    ease->m_b = out;
    float *timer = &ease->m_timer;
    ease->m_on = 1;
    *timer = hold;
    ease->m_cur = in;
}
// The same, with the "on" flag raised before the durations are stored (the fourth case of 0x104E20 only).
static __forceinline void StartSlotEaseOnFirst(CSlotEase *ease, float target, float in, float out, float hold)
{
    ease->m_a = target;
    ease->m_b = out;
    float *timer = &ease->m_timer;
    ease->m_on = 1;
    ease->m_dur = in;
    *timer = hold;
    ease->m_cur = in;
}

static __forceinline void SetSlotLevel(CPlayerCar *car, float level)
{
    car->m_brake = 0.0f;
    car->m_throttle = level;
    car->m_pedal = level;
}

// FUNCTION: 0x00104e20
// The car waits on the start line: at the right moment of the start window a car with a good start gets full throttle and
// the launch boost; until then the cars in odd slots rev their engines now and then, in one of five random patterns.
// Case 3 must use its own store order (StartSlotEaseOnFirst).
void __stdcall CPlayerCar::GetPreRaceDrivingControls(CPlayerCar *car)
{
    CCarSlotState *s = (CCarSlotState *)car;
    CRacerCheckView *r = (CRacerCheckView *)s->m_racer;
    car->m_steer = 0.0f;
    float t = r->m_1350;
    if (t >= 0.0f) {
        t -= g_worldTime;
        if (t >= 0.0f && r->m_1350 * 0.25f > t) {
            if (r->m_goodStart) {
                car->m_boostStart = true;
                car->m_1528 = 1;
                SetSlotLevel(car, 1.0f);
            }
            return;
        }
    }
    int slot = r->m_slot;
    if (!(slot & 1))
        return;
    // the table must be cast at each use
    if (SlotIsIdle(&((CSlotEase *)g_slotRec)[slot])) {
        CSlotEase *rec = &((CSlotEase *)g_slotRec)[slot];
        if (g_slotValue[slot] > 0.0f)
            g_slotValue[slot] -= g_frameTime;
        CRandom *rnd = &g_slotRand;
        g_slotValue[slot] = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        float hold = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        // any other value starts nothing (0x105071)
        switch (g_slotFlagB[slot]) {
        case 0:
            StartSlotEase(rec, 0.4f, 0.2f, 0.01f, hold);
            break;
        case 1:
            StartSlotEase(rec, 0.4f, 0.24f, 0.025f, hold);
            break;
        case 2:
            StartSlotEase(rec, 0.2f, 0.4f, 0.255f, hold);
            break;
        case 3:
            StartSlotEaseOnFirst(rec, 0.2f, 0.25f, 0.185f, hold);
            break;
        case 4:
            StartSlotEase(rec, 0.4f, 0.75f, 0.175f, hold);
            break;
        }
        if (g_slotFlagA[slot] == 0) {
            g_slotFlagA[slot] = rnd->Int() % 3;
            g_slotFlagB[slot] = rnd->Int() % 5;
        } else {
            g_slotFlagA[slot]--;
        }
    }
    StepRevEase(&((CSlotEase *)g_slotRec)[((CRacerSlotView *)s->m_racer)->m_slot]);
    SetSlotLevel(car, ((CSlotEase *)g_slotRec)[((CRacerSlotView *)s->m_racer)->m_slot].m_out);
}

// What 0x105150 reads of the driver object at +0x1568: the steering angle and the speed difference to the target.
struct CDriverSteerView
{
    char  pad0000[0x23C0];
    float m_steerAngle;                       // +0x23C0 steering angle (degrees)
    float m_desiredSpeed;                       // +0x23C4 target speed minus own speed (m/s)
};

// FUNCTION: 0x00105150
// Steering and throttle/brake for a car that follows its racer's target speed: the steering is the
// driver's angle scaled by the AI's max lock, the pedals follow the speed difference with a ramp timer at +0x1574.
void CPlayerCar::FollowSpeed()
{
    CCarSlotState *s = (CCarSlotState *)this;
    CDriverSteerView *d = (CDriverSteerView *)s->m_racer;
    float steer = ClampF(d->m_steerAngle * g_aiTuning.m_maxLock180XDegrees * -0.0055555557f, -1.0f, 1.0f);
    int st = m_powerslide;
    m_steer = steer;
    if (st != 2 && st != 1)
        m_powerslide = 4;
    float diff = ((CDriverSteerView *)s->m_racer)->m_desiredSpeed - m_BC;
    if (diff > 1.0f) {
        m_pedal = 1.0f;
        m_throttle = 1.0f;
        m_brake = 0.0f;
    } else if (0.0f - krBrakeSlowing > diff) {
        Brake(1.0f);
        if (8.9408f > ((CDriverSteerView *)s->m_racer)->m_desiredSpeed)
            s->m_brakingHard = true;
        return;
    } else {
        if (((CRacerLink *)m_racer)->m_raceState != 0) {
            m_throttle = 0.0f;
            m_pedal = 0.0f;
        }
        m_brake = 0.0f;
    }
    float ramp;
    if (s->m_pedalRampEnd > g_worldTime)
        ramp = 1.0f - (s->m_pedalRampEnd - g_worldTime) * 0.5f;
    else
        ramp = 1.0f;
    if (m_throttle != s->m_156C) {
        if (m_throttle == 1.0f && 13.4112f > m_BC)
            s->m_pedalRampEnd = -1.0f;
        else
            s->m_pedalRampEnd = ramp * krBrakeRampTime + g_worldTime;
        ramp = 1.0f - ramp;
    }
    s->m_156C = m_throttle;
    if (m_throttle == 1.0f) {
        m_throttle = ramp;
        m_pedal = ramp;
    } else {
        float v = 1.0f - ramp;
        m_throttle = v;
        m_pedal = v;
    }
}

// The racer record (CRacer) as 0x105340 reads it: the car's own racer (+0x1568), the racer it follows
// (+0x13F4) and that racer's leader (+0x1198).
struct CAiRacer
{
    char      pad0000[0x10DC];
    float     m_time;                   // +0x10DC race time (CRaceProgress::time)
    char      pad10E0[0x1198 - 0x10E0];
    CAiRacer *m_self;                   // +0x1198
    char      pad119C[0x11EE - 0x119C];
    bool      m_boosting;                   // +0x11EE (boost bar flame active)
    bool      m_boostRelease;                   // +0x11EF
    char      pad11F0;
    bool      m_11F1;                   // +0x11F1
    char      pad11F2[0x134C - 0x11F2];
    int       m_raceState;                   // +0x134C (CRaceProgress::state)
    char      pad1350[0x1598 - 0x1350];
    float     m_lastHitTime;                   // +0x1598
    char      pad159C[0x16BC - 0x159C];
    CAiRacer *m_lastMet;                   // +0x16BC
    float     m_lastMetTime;                   // +0x16C0
    char      pad16C4[0x190C - 0x16C4];
    float     m_speedSpread;                   // +0x190C
    char      pad1910[0x1920 - 0x1910];
    int       m_kind;                   // +0x1920 (CRaceProgress::kind)
    char      pad1924[0x2188 - 0x1924];
    bool      m_wantsDrift;                   // +0x2188
    bool      m_2189;                   // +0x2189
    char      pad218A[0x2190 - 0x218A];
    int       m_2190;                   // +0x2190
    char      pad2194[0x23C0 - 0x2194];
    float     m_steerAngle;                   // +0x23C0 steering angle (degrees)
    float     m_desiredSpeed;                   // +0x23C4 target speed minus own speed (m/s)
    char      pad23C8[0x23F8 - 0x23C8];
    int       m_difficultyType;                   // +0x23F8 (0, 1, 2)
    char      pad23FC[0x2413 - 0x23FC];
    bool      m_2413;                   // +0x2413
    bool      m_2414;                   // +0x2414
    bool      m_2415;                   // +0x2415
    char      pad2416[0x2419 - 0x2416];
    bool      m_boostHeld;                   // +0x2419
};
// The racer's CRaceProgress (racer+0x10D0) as 0x105340 reads it in the non-mode-2 arm.
struct CAiProgress
{
    char      pad00[0x0C];
    float     m_time;                   // +0x0C
    char      pad10[0xC8 - 0x10];
    CAiRacer *m_C8;                     // +0xC8 the racer it belongs to
    char      padCC[0x5EC - 0xCC];
    CAiRacer *m_lastMet;                    // +0x5EC the racer last met
    float     m_lastMetTime;                    // +0x5F0 time of that meeting (-1 = none)
};
// CRaceProgress::TimeSinceMarkA's body (0x198190), expanded in line by 0x105340: the mark at +0x1598 of the
// progress's racer is less than `window` seconds old (negative = unset).
static __forceinline bool MarkedWithin(const CAiProgress *p, float window)
{
    if (0.0f > p->m_C8->m_lastHitTime)
        return false;
    if (p->m_C8->m_time > window + p->m_C8->m_lastHitTime)
        return false;
    return true;
}
// The racer last met, if the meeting is less than `window` seconds old.
static __forceinline CAiRacer *MetWithin(const CAiProgress *p, float window)
{
    if (p->m_lastMetTime == -1.0f)
        return 0;
    if (p->m_time > window + p->m_lastMetTime)
        return 0;
    return p->m_lastMet;
}
// The car as 0x105340 reads it (beyond CCarFields).
struct CAiCar
{
    char      pad0000[0xBC];
    float     m_BC;                     // +0xBC
    char      padC0[0x13E4 - 0xC0];
    float     m_hitOutOfControlTime;                   // +0x13E4
    char      pad13E8[0x13F4 - 0x13E8];
    CAiRacer *m_racer;                   // +0x13F4
    char      pad13F8[0x13FC - 0x13F8];
    unsigned char m_buttons;               // +0x13FC
    char      pad13FD[3];
    float     m_throttle;                   // +0x1400
    float     m_brake;                   // +0x1404
    float     m_steer;                   // +0x1408
    char      pad140C[0x1414 - 0x140C];
    float     m_pedal;                   // +0x1414
    char      pad1418[0x1470 - 0x1418];
    float     m_changeUpRpm;                   // +0x1470
    char      pad1474[0x149C - 0x1474];
    float     m_engineSpeed;                   // +0x149C
    float     m_shiftTime;                   // +0x14A0
    int       m_shifting;                   // +0x14A4
    char      pad14A8[0x14C8 - 0x14A8];
    int       m_gear;                   // +0x14C8 gear
    char      pad14CC[0x1524 - 0x14CC];
    int       m_powerslide;                   // +0x1524
    char      pad1528[0x1534 - 0x1528];
    float     m_1534;                   // +0x1534
    char      pad1538[0x1552 - 0x1538];
    bool      m_brakingHard;                   // +0x1552
    char      pad1553[0x1568 - 0x1553];
    CAiRacer *m_driver;                   // +0x1568
    float     m_156C;                   // +0x156C
    char      pad1570[0x1574 - 0x1570];
    float     m_pedalRampEnd;                   // +0x1574
    float     m_stuckTime;                   // +0x1578
    float     m_reverseTime;                   // +0x157C
};

// Backing out after getting stuck: reverse with the wheels turned away for as long as m_reverseTime runs, then stop and drive on
// in first gear.
static __forceinline void BackOutOfTrouble(CPlayerCar *self, CAiCar *c)
{
        c->m_reverseTime -= g_frameTime;
        if (c->m_reverseTime <= 0.0f) {
            c->m_reverseTime = 0.0f;
            if (g_k3A69C4 > c->m_BC) {
                c->m_reverseTime = -1.0f;
                c->m_gear = 1;
                c->m_shifting = 1;
                c->m_shiftTime = 0.35f;
                c->m_pedal = 0.0f;
                c->m_throttle = 0.0f;
                c->m_brake = 0.0f;
                return;
            }
            self->Brake(1.0f);
            c->m_brakingHard = true;
            return;
        }
        c->m_pedal = 0.0f;
        c->m_throttle = 0.0f;
        c->m_brake = 1.0f;
        float d = ClampedDotR(*(CVec4 *)self->m_matrix, *(CVec4 *)((char *)c->m_racer + 0x18E0));
        if (-0.1f > d)
            c->m_steer = -1.0f;
        else
            c->m_steer = d > g_k3A69C4 ? 1.0f : 0.0f;
        return;
}

// The pedal settings must be written out in each case, `ramp` must be set in an else, the two "last met" tests must keep
// their two spellings, and the five redundant parentheses (`revving`, the 5 mph test, `ramp`, the krBigMinSpeed test,
// the 13.4112f test) must stay: they decide the operand order of other sums.
// FUNCTION: 0x00105340
// Steering and throttle/brake for the AI-driven car (called from Controls when the racer's mode is 1): a
// reverse/recover countdown (+0x157C), a standstill detector (+0x1578), the steering from the driver's angle
// (drift lock when drifting) and the pedals from the speed difference to the target, with the ramp timer at +0x1574.
void CPlayerCar::GetRacingDrivingControls()
{
    static float g_41A4AC = 0.5f;       // 0x0041A4AC
    CPlayerCar *self = this;
    CAiCar *c = (CAiCar *)this;
    CAiRacer *drv = c->m_driver;
    bool drifting = drv->m_2190 != 0 && drv->m_2189;
    bool revving = c->m_changeUpRpm <= (c->m_engineSpeed * 9.549296f);
    if (c->m_reverseTime != -1.0f) {
        BackOutOfTrouble(this, c);
        return;
    }
    if (!(krLowThrottle > drv->m_speedSpread) || !(drv->m_desiredSpeed > 0.0f) || !((c->m_BC * 2.2369363f) < 5.0f)) {
        c->m_stuckTime = -1.0f;
    } else if (c->m_stuckTime == -1.0f) {
        c->m_stuckTime = 1.0f;
    } else {
        c->m_stuckTime -= g_frameTime;
        if (c->m_stuckTime <= 0.0f) {
            c->m_reverseTime = 2.0f;
            c->m_stuckTime = -1.0f;
            c->m_gear = -1;
            c->m_shifting = 1;
            c->m_shiftTime = 0.35f;
            c->m_pedal = 0.0f;
            c->m_throttle = 0.0f;
            c->m_brake = 0.0f;
            c->m_steer = 0.0f;
            return;
        }
    }
    float lock;
    if (drv->m_wantsDrift && (drv->m_2413 || drv->m_2414))
        lock = drv->m_steerAngle * g_aiTuning.m_driftMaxLock180XDegrees;
    else
        lock = drv->m_steerAngle * g_aiTuning.m_maxLock180XDegrees;
    float steer = ClampF(lock * -0.0055555557f, -1.0f, 1.0f);
    drv = c->m_driver;
    CAiRacer *r = c->m_racer;
    if (drv->m_difficultyType != 2) {
        CAiProgress *p = (CAiProgress *)((char *)r + 0x10D0);
        CAiRacer *met;
        if (MarkedWithin(p, c->m_hitOutOfControlTime) && (met = MetWithin(p, c->m_hitOutOfControlTime)) != 0 && met->m_kind == 0) {
            c->m_1534 = 0.05f;
            switch (drv->m_difficultyType) {
            case 0:
                if (((CRaceProgress *)p)->TimeSinceMarkA(c->m_hitOutOfControlTime * g_41A4AC)) {
                    steer = c->m_steer;
                } else {
                    // MATCH_VOLATILE: the sign must be read back from memory (also in aibehaviour.cpp 0x169E80 / 0x16A4E0).
                    MATCH_VOLATILE union { float f; unsigned u; } sign;
                    sign.f = steer;
                    sign.u = (sign.u & 0xBF800000u) | 0x3F800000u;
                    steer = 0.0f - sign.f;
                }
                break;
            case 1:
                steer = c->m_steer;
                break;
            }
        }
    } else {
        CAiProgress *p = (CAiProgress *)((char *)r + 0x10D0);
        if (MarkedWithin(p, c->m_hitOutOfControlTime) && p->m_lastMetTime != -1.0f && !(p->m_time > p->m_lastMetTime + c->m_hitOutOfControlTime) &&
            p->m_lastMet && p->m_lastMet->m_kind == 0)
            c->m_1534 = g_k3A69C4;
    }
    c->m_steer = steer;
    if (drv->m_wantsDrift) {
        if (drv->m_2413) {
            if (drv->m_2415) {
                c->m_powerslide = 2;
                c->m_steer = 1.0f;
            }
        } else if (drv->m_2414 && drv->m_2415) {
            c->m_powerslide = 1;
            c->m_steer = -1.0f;
        }
        float diff = drv->m_desiredSpeed - c->m_BC;
        if (diff > 1.0f) {
            c->m_brake = 0.0f;
            c->m_pedal = 1.0f;
            c->m_throttle = 1.0f;
            goto ramp;
        }
        if ((0.0f - krBigMinSpeed) > diff)
            goto reverse;
        c->m_brake = 0.0f;
        if (!revving) {
            c->m_pedal = 0.0f;
            c->m_throttle = 0.0f;
        } else {
            c->m_pedal = 1.0f;
            c->m_throttle = 1.0f;
        }
        goto ramp;
    } else {
        int st = c->m_powerslide;
        if (st != 2 && st != 1)
            c->m_powerslide = 4;
        float diff = drv->m_desiredSpeed - c->m_BC;
        if (diff > 1.0f) {
            c->m_pedal = 1.0f;
            if (r->m_raceState == 0)
                goto ramp;
            c->m_brake = 0.0f;
            c->m_throttle = 1.0f;
            goto ramp;
        }
        if (!drifting && 0.0f - krSlideSpeed > diff)
            goto reverse;
        if (!revving) {
            c->m_pedal = 0.0f;
            c->m_throttle = 0.0f;
            c->m_brake = 0.0f;
        } else {
            c->m_brake = 0.0f;
            c->m_pedal = 1.0f;
            c->m_throttle = 1.0f;
        }
        goto ramp;
    }
reverse:
    self->Brake(1.0f);
    drv = c->m_driver;
    if (8.9408f > drv->m_desiredSpeed)
        c->m_brakingHard = true;
tail:
    if (drv->m_boosting && !drv->m_11F1)
        drv->m_boostRelease = true;
done:
    drv = c->m_driver;
    if (drv->m_boosting) {
        c->m_buttons = 4;
        c->m_brake = 0.0f;
        return;
    }
    c->m_buttons = 0;
    return;
ramp:
    {
        float ramp;
        if (c->m_pedalRampEnd > g_worldTime)
            ramp = 1.0f - ((c->m_pedalRampEnd - g_worldTime) * 0.5f);
        else
            ramp = 1.0f;
        if (c->m_throttle != c->m_156C) {
            if ((c->m_throttle == 1.0f) && (13.4112f > c->m_BC))
                c->m_pedalRampEnd = -1.0f;
            else
                c->m_pedalRampEnd = ramp * krBrakeRampTime + g_worldTime;
            ramp = 1.0f - ramp;
        }
        c->m_156C = c->m_throttle;
        if (c->m_throttle == 1.0f) {
            c->m_throttle = ramp;
            c->m_pedal = ramp;
        } else {
            c->m_throttle = 1.0f - ramp;
            c->m_pedal = 1.0f - ramp;
        }
    }
    if (drv->m_boostHeld && c->m_gear > 0) {
        if (!drv->m_boosting)
            ((CBoostBar *)((char *)drv + 0x119C))->TryStart((CCarEntity *)self);
        goto done;
    }
    goto tail;
}

// What 0x105AA0 reads of the car beyond CCarFields.
struct CCarAimView
{
    char     pad0000[0x9F0];
    float    m_9F0;                     // +0x9F0 (the gearbox's y argument)
    char     pad9F4[0x1448 - 0x9F4];
    CGearbox m_gearbox;                 // +0x1448
};
// What it writes: the same block 0x1204C0 resets.
struct CCarAimState
{
    char     pad0000[0x148C];
    float    m_torqueKnee1;                    // +0x148C
    float    m_torqueKnee2;                    // +0x1490
    char     pad1494[0x149C - 0x1494];
    float    m_engineSpeed;                    // +0x149C
    float    m_shiftTime;                    // +0x14A0
    int      m_shifting;                    // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;                    // +0x14C8
    char     pad14CC[0x14D0 - 0x14CC];
    float    m_14D0;                    // +0x14D0
    float    m_14D4;                    // +0x14D4
};
struct CCarDriverSpeed { char pad0000[0x23D8]; float m_matchedSpeed; };   // the object at +0x1568

// FUNCTION: 0x00105aa0
// Sets the car to the speed its driver asks for, along the way it moves (or points, if it stands), with the engine speed
// and gear that go with it. Only on a flat surface.
void CPlayerCar::SetSpeedAlongRoad()
{
    CCarAimState *a = (CCarAimState *)this;
    CCarAimView *g = (CCarAimView *)this;
    if (!IsTouchingLevelSurface((CCarView *)this, true, 30.0f))
        return;
    float speed = ((CCarDriverSpeed *)((CCarSlotState *)this)->m_racer)->m_matchedSpeed;
    CVec4 dir;
    dir = *(CVec4 *)&m_velocityX;
    if (LengthSq(dir) < kVec4ZeroLenSq)
        dir = m_matrix->row[2];
    else
        dir.Normalise();
    dir *= speed;
    ((CVehicle *)this)->SetVelocityRatios(dir);
    a->m_engineSpeed = (a->m_torqueKnee2 + a->m_torqueKnee1) * 0.5f;
    a->m_gear = g->m_gearbox.Select(a->m_engineSpeed, 0.0f, m_BC, g->m_9F0);
    a->m_14D0 = -1.0f;
    a->m_14D4 = 1.0f;
    a->m_shiftTime = -1.0f;
    a->m_shifting = 0;
}
// 0x105FC0's result record (the stack block it fills).
struct CNearResult { float a; float b; bool x; bool y; bool z; };
void __stdcall GradePlayerDistance(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best);

// What 0x105BD0 reads and writes of the car (this) and of the driver object at +0x1568.
struct CNearCarView
{
    char         pad0000[0x216];
    signed char  m_streamSection;                 // +0x216 section index of the slot car being followed (0xFF = none)
    char         pad217[0x1534 - 0x217];
    float        m_1534;                // +0x1534
    char         pad1538[0x1550 - 0x1538];
    bool         m_fullPhysics;                // +0x1550
    char         pad1551[2];
    bool         m_1553;                // +0x1553
    char         pad1554[4];
    int          m_playerPlace;                // +0x1558
    float        m_distanceShare;                // +0x155C
    float        m_playerDistSq[2];             // +0x1560 squared distance of each local racer
    struct CNearDriverView *m_driver;     // +0x1568
};
struct CNearDriverView
{
    char         pad0000[0x1688];
    bool         m_1688;                // +0x1688
    char         pad1689[0x1920 - 0x1689];
    int          m_kind;                // +0x1920
    char         pad1924[0x19BC - 0x1924];
    signed char  m_slot;                // +0x19BC
    char         pad19BD[0x1B93 - 0x19BD];
    bool         m_1B93;                // +0x1B93
    char         pad1B94[0x2100 - 0x1B94];
    float        m_2100;                // +0x2100
    char         pad2104[0x2198 - 0x2104];
    bool         m_ignoreAvoidSpeed;                // +0x2198
    char         pad2199[0x245D - 0x2199];
    bool         m_245D;                // +0x245D
    char         pad245E[0x27D9 - 0x245E];
    bool         m_watching;                // +0x27D9
};
struct CNearSlotCarView { char pad0000[0x4ACC]; int m_playerIndex; };      // +0x4ACC section of the slot car

// The nearest local racer (squared distance into m_playerDistSq per racer) in whose loaded part of the world the car is.
// best and nearest must be the caller's locals, changed through the pointers.
static __forceinline void NearestRacer(CPlayerCar *car, CNearCarView *s, float *best, CRacer **nearest, int &i)
{
    s->m_playerPlace = 0;
    s->m_distanceShare = 1.0f;
    for (i = 0; i < g_raceState.numLocal; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        const CMatrix *m = car->m_matrix;
        CVec4 p;
        p = ((CB3PlayerCar *)r)->GetPosition();
        CVec4 d = Vec4Sub(p, m->row[3]);
        float d2 = LengthSq(d);
        s->m_playerDistSq[i] = d2;
        if (WorldSectionAt(&g_worldStreams[i], &car->m_matrix->row[3]) != -1 && d2 < *best) {
            *nearest = r;
            *best = d2;
        }
    }
}
// The nearest local racer, the section of its slot car (0xFF = no racer) and the grades of its distance in *out.
static __forceinline void FollowNearest(CPlayerCar *car, CNearCarView *s, CNearResult *out, float *best, CRacer **nearest, int &i)
{
    NearestRacer(car, s, best, nearest, i);
    if (*nearest) {
        int sec = ((CNearSlotCarView *)g_slotCars[((CNearDriverView *)*nearest)->m_slot].car)->m_playerIndex;
        car->m_streamIndex = (signed char)sec;
        s->m_streamSection = (signed char)WorldSectionAt(&g_worldStreams[(signed char)sec], &car->m_matrix->row[3]);
    } else {
        s->m_streamSection = (signed char)0xFF;
    }
    GradePlayerDistance(car, out, *nearest, *best);
}

// FUNCTION: 0x00105bd0
// Decides how much of an AI car runs, by its distance to the nearest local player: near ones get the full physics
// (EnterFullPhysics), far ones only follow the road (LeaveFullPhysics); in between the parts of the car are switched off one by one.
// `out` must be used in place, without locals for its members.
void CPlayerCar::UpdateDetailLevel()
{
    CNearCarView *s = (CNearCarView *)this;
    CNearResult out;
    float best = FLT_MAX;
    CRacer *nearest = 0;
    int i;                              // must be one counter for both racer loops
    out.a = 0.0f;
    out.b = 0.0f;
    out.x = false;
    out.y = false;
    out.z = false;
    if (s->m_driver->m_kind == 0) {
        if (s->m_driver->m_watching) {
            FollowNearest(this, s, &out, &best, &nearest, i);
        } else {
            out.x = true;
            out.y = true;
            out.z = true;
            out.a = 1.0f;
            out.b = 1.0f;
        }
    } else {
        FollowNearest(this, s, &out, &best, &nearest, i);
    }
    if (s->m_driver->m_1688)
        out.z = true;
    else if (s->m_driver->m_245D || !s->m_driver->m_1B93)
        out.z = false;
    s->m_driver->m_245D = false;
    if (out.x) {
        s->m_driver->m_2100 = 1.0f - out.a;
        s->m_driver->m_ignoreAvoidSpeed = out.a != 1.0f;
        s->m_1534 = out.b * 0.97f + 0.03f;
    } else {
        s->m_driver->m_2100 = 0.0f;
        s->m_driver->m_ignoreAvoidSpeed = true;
        s->m_1534 = 0.03f;
    }
    if (s->m_driver->m_1688)
        s->m_1534 = 0.03f;
    if (!out.y)
        m_flags1353 |= 2;
    if (s->m_1553 && out.x)
        s->m_1553 = false;
    else if (!out.z)
        m_flags1353 |= 0x18;
    if (s->m_fullPhysics != out.x) {
        if (out.x)
            EnterFullPhysics();
        else
            LeaveFullPhysics();
    }
}

// What 0x106370 reads of the racer record the car follows.
struct CFollowRacerView
{
    char         pad0000[0x1920];
    int          m_kind;                // +0x1920
    char         pad1924[0x19BC - 0x1924];
    signed char  m_slot;                // +0x19BC local slot
    char         pad19BD[0x27D0 - 0x19BD];
    signed char  m_playerIndex;                // +0x27D0
};
struct CFollowState
{
    char         pad0000[0x153E];
    bool         m_behindPlayer;                // +0x153E
    char         pad153F[0x1554 - 0x153F];
    signed char  m_comparedPlayer;                // +0x1554 slot of the racer being followed
    char         pad1555[3];
    int          m_playerPlace;                // +0x1558 2 = ahead of it, 3 = behind (1 = no racer)
    float        m_distanceShare;                // +0x155C
    float        m_playerDistSq[2];             // +0x1560
    CRacer      *m_driver;                // +0x1568
};

// Where the bands of distance end, as parts of the range.
static const float kNearBands[5] = { 0.0f, 0.1f, 0.4f, 0.5f, 1.0f };    // 0x0039A85C

// FUNCTION: 0x00105fc0
// Grades the squared distance to the nearest local racer against a range (140^2 or 125^2 by +0x1550): out->x when
// inside it, out->a the ramp across the outer band (0.5-1.0 of the range), out->y inside 0.4, out->b/out->z the ramp
// across 0.1-0.4.
void __stdcall GradePlayerDistance(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best)
{
    CONV_STACK(car);
    CNearCarView *s = (CNearCarView *)car;
    if (!nearest || s->m_streamSection == (signed char)0xFF)
        return;
    float range;
    if (((CRaceProgress *)((char *)s->m_driver + 0x10D0))->RacerAhead((CRaceProgress *)((char *)nearest + 0x10D0)))
        range = s->m_fullPhysics ? krNearRangeLongSq : krNearRangeShortSq;
    else
        range = s->m_fullPhysics ? krBehindLongSq : krFollowCloseSq;
    if (best > range)
        return;
    out->x = true;
    float d[6];
    int i = 5;
    int band = i;
    do {                                // the first compare reads d[5], never written: any band >= 4 is the same
        i--;
        d[i] = kNearBands[i] * range;
        if (d[i + 1] >= best)
            band = i;
    } while (i != 0);
    if (band <= 3)
        out->a = 1.0f - ClampF((best - d[3]) / (d[4] - d[3]), 0.0f, 1.0f);
    if (band <= 2)
        out->y = true;
    if (band <= 1) {
        out->b = 1.0f - ClampF((best - d[1]) / (d[2] - d[1]), 0.0f, 1.0f);
        out->z = out->b > 0.0f;
    }
}

// 0x0064AE18, stride 0x3C: per racer slot timers (hud/countdownwidget.h has the full view).
struct CRacerTimerRec { float timeLeft; char pad04[0x3C - 4]; };
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimerRec (*)[])  // 0x0064AE18

void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)

// The game-mode object at g_session+0x1B8; only slot 44 (+0xB0) is called here.
struct CSessionModeV44
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23();
    virtual void S24(); virtual void S25(); virtual void S26(); virtual void S27();
    virtual void S28(); virtual void S29(); virtual void S30(); virtual void S31();
    virtual void S32(); virtual void S33(); virtual void S34(); virtual void S35();
    virtual void S36(); virtual void S37(); virtual void S38(); virtual void S39();
    virtual void S40(); virtual void S41(); virtual void S42(); virtual void S43();
    virtual bool IsRoadRage();
};
// What 0x106150 reads and clears of the racer record.
struct CResetRacer
{
    char   pad0000[0x19BC];
    signed char m_slot;                 // +0x19BC local slot
    char   pad19BD[0x19C0 - 0x19BD];
    CVec4  m_driveDir;                      // +0x19C0
    CVec4  m_lastDriveDir;                      // +0x19D0
};
struct CResetCar
{
    char          pad0000[0x210];
    char          m_crashed;                // +0x210 timer valid
    char          pad211[0x218 - 0x211];
    signed char   m_racerIndex;                // +0x218 racer slot
    char          pad219[0x1550 - 0x219];
    bool          m_fullPhysics;               // +0x1550
    char          pad1551[0x1568 - 0x1551];
    CResetRacer  *m_racer;              // +0x1568
};

// FUNCTION: 0x00106150
// The car is too far from the players for the full physics: puts it back in one piece and clears its forces and contacts.
// The flags must be changed through a pointer, and the zero vectors stored through .v.
void CPlayerCar::LeaveFullPhysics()
{
    CResetCar *c = (CResetCar *)this;
    CB3CollidingBody *v = (CB3CollidingBody *)this;
    c->m_fullPhysics = false;
    if (c->m_crashed) {
        int slot = c->m_racerIndex;
        g_racerTimers[slot].timeLeft = -1.0f;
        ClearCrashingBodies((CEntityTable *)&g_carMgr, slot);
    } else if (((CSessionModeV44 *)*(void **)((char *)g_session + 0x1B8))->IsRoadRage()) {
        ((CEntityTable *)&g_carMgr)->ResetRacerSlot(c->m_racer->m_slot);
    }
    ZeroForcesV();
    m_surface = 0;
    m_contactKind = 0;
    m_touching = 0;
    m_211 = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_63 = 0;
        m_wheels[i].m_60 = 0;
        m_wheels[i].m_28 = 0;
    }
    CVec4 *p160 = &v->m_contactPoint;
    unsigned char *flags = &m_flags1353;
    *flags |= 0x1F;
    m_touching = 0;
    __m128 z = _mm_setzero_ps();
    memset(p160, 0, 0x60);
    v->m_contactSurface = 0;
    v->m_contactKind = 0;
    m_powerslide = 0;
    v->m_contactNormal.v = z;
    v->m_hitStrength = 0.0f;
    CResetRacer *r = c->m_racer;
    p160->v = z;
    r->m_driveDir.v = z;
    r->m_lastDriveDir.v = z;
}

// FUNCTION: 0x00106290
// The car comes near a player: places it on the road and starts its full physics at its speed.
// The forces must be cleared with CPlayerCar::ZeroForcesV, not the base's ZeroForces.
void CPlayerCar::EnterFullPhysics()
{
    CCarSlotState *s = (CCarSlotState *)this;
    CRacerLink *racer = (CRacerLink *)m_racer;
    if (racer->m_route && (racer->m_route->table->entries[racer->m_routeIndex * 10 + 3] & 7) == 5) {
        CB3AICar::PutBackOnRoad((CB3AICar *)s->m_racer, *((bool *)&g_raceState + 0x16));   // byte at 0x73A19A (CRaceState +0x16)
        return;
    }
    CDriverView *d = (CDriverView *)s->m_racer;
    float t;
    if (d->m_cornerKind == 0 && d->m_cornerStage == 1)
        t = d->m_roadTargetSpeed;
    else
        t = m_BC;
    SetCarMatrix((CB3CollidingBody *)this, m_matrix);
    ZeroForcesV();
    if (ResetOnTrack(0, 0)) {
        Func_1204C0(t);
        s->m_fullPhysics = true;
    }
}

// FUNCTION: 0x00106370
// Which local player this car is compared with, whether it is ahead of that player or behind, and how far away (0 at
// 40 m, 1 at about 140 m). IsAhead (0x194200) must be called as the member.
void CPlayerCar::UpdatePlayerPlace()
{
    CFollowState *f = (CFollowState *)this;
    CFollowRacerView *r = (CFollowRacerView *)m_racer;
    if (r->m_kind == 0) {
        f->m_playerPlace = 1;
        f->m_distanceShare = 0.0f;
        f->m_comparedPlayer = r->m_playerIndex;
        f->m_behindPlayer = false;
        return;
    }
    if (g_raceState.numLocal == 1)
        f->m_comparedPlayer = 0;
    else
        f->m_comparedPlayer = r->m_slot % 2;
    CRacer *other = g_raceState.numLocal ? &g_raceState.racerPool[f->m_comparedPlayer] : 0;
    if (f->m_driver->progress.IsAheadOf(&other->progress))
        f->m_playerPlace = 2;
    else
        f->m_playerPlace = 3;
    f->m_distanceShare = (f->m_playerDistSq[f->m_comparedPlayer] - krNearRangeInnerSq) * 5.5555556e-5f;
    f->m_distanceShare = ClampF(f->m_distanceShare, 0.0f, 1.0f);
    f->m_behindPlayer = f->m_playerPlace == 3;
}

// ==== data this file owns ====
#include "core/startvalue.h"
float g_slotValue[7];                                    // 0x00478934
CSlotRecord g_slotRec[6];                                // 0x00478950
int g_slotFlagA[6];                                      // 0x004789F8
CRandom g_slotRand;                                      // 0x00478A10
int g_slotFlagB[6];                                      // 0x00478A18
// ==== end of data ====
