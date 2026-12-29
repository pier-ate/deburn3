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
#include "core/rdataconst.h"
#include <float.h>
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/collidingbody.h"
#include "world/entitymgr.h"
#include "vehicle/slottables.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "ai/b3aicar.h"
#include "ai/airoad.h"
#include "ai/b3aidriver.h"
#include "ai/aiavoidance.h"
#include "hud/countdownwidget.h"        // g_racerTimers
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

const float krBrakeAboveSpeed = 30.0f * krMphToMps;                          // 0x005A39EC 13.4112 30 mph
const float krBrakeSlowing = 5.0f * krMphToMps;                         // 0x005A3A20 2.2352 5 mph
const float krDriftOverSpeed = 30.0f * krMphToMps;                         // 0x005A3A10 13.4112 30 mph
const float krBehindLongSq = krNearRangeLongSq;                         // 0x005A39E0 19600
const float krBehindSimplePhysicsSq = krNearRangeShortSq;                       // 0x005A39FC 15625
const float krRearInnerSq = krNearRangeInnerSq;                         // 0x005A3A04 1600

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants363(float r) { return r * krFullLevel + r * krFullTimer; }

#include "core/maths.h"
#include "traffic/carview.h"
#include "vehicle/raceposition.h"

#include "vehicle/entitytable.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtAICar
#include "vehicle/snapshotbuffer.h"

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

// FUNCTION: 0x00104890
// One frame of the revving on the start line: the throttle rises to the target on a smoothstep, then falls back to 0 in a
// straight line.
__declspec(noinline) void StepRevEase(CSlotRecord *s)
{
    if (s->m_holdTime > 0.0f)
        s->m_holdTime -= g_frameTime;
    if (s->m_easingIn) {
        if (s->m_timeLeft > 0.0f) {
            float t = 1.0f - s->m_timeLeft / s->m_riseTime;
            float k;
            if (0.0f > t)
                k = 0.0f;
            else if (t >= 1.0f)
                k = 1.0f;
            else
                // A smoothstep. The first t must be computed again from the fields.
                k = (1.0f - s->m_timeLeft / s->m_riseTime) * (3.0f - t * krEaseSlope) * t;
            s->m_level = k * s->m_target;
            s->m_timeLeft -= g_frameTime;
        } else {
            s->m_easingIn = 0;
            s->m_timeLeft = s->m_fallTime;
            s->m_level = s->m_target;
        }
    } else if (s->m_timeLeft > 0.0f) {
        float b = s->m_target;
        s->m_level = (1.0f - s->m_timeLeft / s->m_fallTime) * (0.0f - b) + b;
        s->m_timeLeft -= g_frameTime;
    }
}

// FUNCTION: 0x001049a0
// The base virtual slot 6 (InitRacerSlot's base): ties the car to its racer and clears its AI state and the racer's
// start-line revving. Returns true.
bool CVehicle::InitRacerSlotBase(void *racer)
{
    CVehicle *s = this;
    ((CCarSlot9Base *)this)->CCarSlot9Base::PrepareCar((CPlayerInput *)racer);   // 0x11A8F0: the base's slot 6
    s->m_distanceShare = 0.0f;
    s->m_playerDistSq[0] = FLT_MAX;
    s->m_playerDistSq[1] = FLT_MAX;
    s->m_driver = (CRacer *)racer;
    s->m_lastPedal = 0.0f;
    s->m_boostEndedTime = -1.0f;
    s->m_pedalRampEnd = -1.0f;
    s->m_reverseTime = -1.0f;
    s->m_stuckTime = -1.0f;
    s->m_brakingHard = false;
    s->m_aheadOfTime = false;
    s->m_playerPlace = PLAYERPLACE_NONE;
    s->m_comparedPlayer = 0;
    s->m_fullPhysics = true;
    s->m_lastFullPhysics = true;
    g_slotRand.b = 0xDEADF00D;
    g_slotRand.a = 0x21520FF2;
    char *slot = &((CRacer *)racer)->progress.slot;
    CSlotRecord *r = &g_startRevs[*slot];
    r->m_timeLeft = 0.0f;
    r->m_easingIn = 0;
    g_revPattern[*slot] = 0;
    g_revsUntilNewPattern[*slot] = 0;
    g_revPause[*slot] = 0.0f;
    return true;
}

#pragma inline_depth(0)                 // must call IsNearZero (0x19FB0, 0x3B060) and the CVec4 operators (0x115C0, 0x116A0, 0x11640)
// FUNCTION: 0x00104a90
// Virtual slot 0 of the shared car interface: per-frame update of an AI car: how near it is to the players; then, while it
// waits for the race, 50 mph and an engine speed that rises slowly with the time, or in the race the speed the driver asks for
// (that of the car it matches, or a little more of its own in a corner it drifts); then the physics, if the car is simulated in
// full. Here and below `car`, `self`, `vehicle` and `s` are all the same car, seen as CPlayerCar or as CVehicle.
void CAICarSlots::Update(int arg)
{
    CPlayerCar *car = (CPlayerCar *)this;
    CVehicle *s = (CVehicle *)this;
    car->UpdateDetailLevel();
    car->UpdatePlayerPlace();
    if (!s->m_fullPhysics) {
        car->m_collisionOff |= 0x1b;    // with ClearContactState's 4: no collisions at all (the bits: vehicle/carfields.h)
        int unused;
        ClearContactState(unused, car);
    }
    if (car->m_racer->progress.state == RACESTATE_ROLLING_START) {
        // Must call CVehicle's own members here and at SetVelocityRatios below, not the ones of playercar.h.
        ((CVehicle *)g_slotCars[car->m_racer->progress.slot].car)->SetForwardSpeed(kr50MilesPerHour);
        float pulse = g_worldTime * 0.16666667f + 0.75f;
        float blend = (car->m_gearbox.m_knee1 * 1.25f + car->m_gearbox.m_knee2) * 0.35f;
        car->m_gearbox.m_engineSpeed = blend * pulse;
        car->m_throttle = 1.0f;
        car->m_pedal = 1.0f;
    } else if (s->m_fullPhysics) {
        if (!car->m_crashed) {
            // The two parts of the driver are cast, not taken with Planner() and Driver(): inline_depth is 0 here.
            CRacer *d = s->m_driver;
            if (((CAIPlanner *)d->progress.planner)->m_attackMode == ATTACK_MATCH_SPEED) {
                car->SetSpeedAlongVelocity();
            } else if (((CAIPlanner *)d->progress.planner)->m_wantsDrift && !IsNearZero(((CB3AIDriver *)d->progress.planner)->m_catchupAccel)) {
                CVec4 velocity;
                velocity.v = ((CVec4 *)&car->m_velocityX)->v;   // no call: inline_depth is 0 here
                CVec4 dir;
                dir.v = velocity.v;
                if (IsNearZero(dir))
                    dir = car->m_matrix->row[2];
                else
                    dir.Normalise();
                dir *= ((CB3AIDriver *)s->m_driver->progress.planner)->m_catchupAccel * g_frameTime;
                velocity.v = _mm_add_ps(velocity.v, dir.v);
                ((CVehicle *)this)->SetVelocityRatios(velocity);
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
    CVehicle *t = (CVehicle *)this;
    if (t->m_boostEndedTime != -1.0f && t->m_boostEndedTime <= g_worldTime)
        t->m_boostEndedTime = -1.0f;
    if (m_gearbox.m_gear == -1) {
        m_brake = 0.0f;
        m_throttle = v;
        m_pedal = 0.0f;
    } else if (m_gearbox.m_gear != 0) {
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
    CVehicle *s = (CVehicle *)this;
    s->m_brakingHard = false;
    bool crashModeOver = car->m_racer->progress.finalScore.finishReason == FINISH_OUT && g_game.IsCrashMode();
    if (car->m_racer->progress.active && !crashModeOver) {
        if (car->m_racer->progress.state == RACESTATE_ROLLING_START)
            car->FollowSpeed();
        else if (car->m_racer->progress.driveStage == DRIVESTAGE_RACING)
            car->GetRacingDrivingControls();
        else
            CPlayerCar::GetPreRaceDrivingControls(car);
        if (kTenth > car->m_speed)
            car->m_steer = 0.0f;
        car->m_fullSteerTime = 0.0f;
    } else {
        car->m_pedal = 0.0f;
        car->m_throttle = 0.0f;
        car->m_steer = 0.0f;
    }
    if (car->m_racer->progress.state != RACESTATE_ROLLING_START) {
        car->m_throttle = car->m_pedal * car->m_accelMultiplier;
        if (car->m_throttle > krFullThrottle)
            car->m_throttle = krFullThrottle;
    }
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();     // 0x11ECF0: the base's slot 9
}

// The AI car's virtual functions, written out (vehicle/cartables.h).
extern const SRaceCarTable g_vtAICar = {                                            // 0x003B1240
    CAR_SLOT(CAICarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CVehicle::InitRacerSlotBase),
    CAR_SLOT(SCarNoSlot::None), CAR_SLOT(CCarView::DoCrashBreaker), CAR_SLOT(CAICarSlots::Controls) };

static __forceinline bool SlotIsIdle(const CSlotRecord *ease)
{
    return 0.0f >= ease->m_timeLeft && !ease->m_easingIn;
}

// Starts a rev: up to `target` in `in` seconds, then back in `out`.
// The hold timer must be set through a pointer.
static __forceinline void StartSlotEase(CSlotRecord *ease, float target, float in, float out, float hold)
{
    ease->m_target = target;
    ease->m_riseTime = in;
    ease->m_fallTime = out;
    float *timer = &ease->m_holdTime;
    ease->m_easingIn = 1;
    *timer = hold;
    ease->m_timeLeft = in;
}
// The same, with the "on" flag raised before the durations are stored (the fourth case of 0x104E20 only).
static __forceinline void StartSlotEaseOnFirst(CSlotRecord *ease, float target, float in, float out, float hold)
{
    ease->m_target = target;
    ease->m_fallTime = out;
    float *timer = &ease->m_holdTime;
    ease->m_easingIn = 1;
    ease->m_riseTime = in;
    *timer = hold;
    ease->m_timeLeft = in;
}

static __forceinline void SetSlotLevel(CPlayerCar *car, float level)
{
    car->m_brake = 0.0f;
    car->m_throttle = level;
    car->m_pedal = level;
}

// FUNCTION: 0x00104e20
// The car does not race (it waits on the start line, or has been stopped). In the last quarter of the countdown a car with a
// good start gets full throttle and the launch boost; until then the cars in odd slots rev their engines now and then, in one
// of five random patterns.
// The pause between two revs has no effect, probably a mistake of the original: g_revPause is counted down and at once set anew,
// and nothing waits for `hold` (m_holdTime) either, so the next rev starts as soon as the last has ended.
// Case 3 must use its own store order (StartSlotEaseOnFirst).
void __stdcall CPlayerCar::GetPreRaceDrivingControls(CPlayerCar *car)
{
    CVehicle *s = (CVehicle *)car;
    CRacer *r = s->m_driver;
    car->m_steer = 0.0f;
    float t = r->progress.startTime;
    if (t >= 0.0f) {
        t -= g_worldTime;
        if (t >= 0.0f && r->progress.startTime * 0.25f > t) {
            if (r->progress.Driver().m_goodStart) {
                car->m_boostStart = true;
                car->m_goodStart = 1;
                SetSlotLevel(car, 1.0f);
            }
            return;
        }
    }
    int slot = r->progress.slot;
    if (!(slot & 1))
        return;
    if (SlotIsIdle(&g_startRevs[slot])) {
        CSlotRecord *rec = &g_startRevs[slot];
        if (g_revPause[slot] > 0.0f)
            g_revPause[slot] -= g_frameTime;
        CRandom *rnd = &g_slotRand;
        g_revPause[slot] = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        float hold = 1.5f * ((float)rnd->Int() * g_breakerRandScale);
        // Five ways to press the pedal, one at random (below); the numbers mean nothing else. Any other starts nothing (0x105071).
        switch (g_revPattern[slot]) {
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
        if (g_revsUntilNewPattern[slot] == 0) {
            g_revsUntilNewPattern[slot] = rnd->Int() % 3;
            g_revPattern[slot] = rnd->Int() % 5;
        } else {
            g_revsUntilNewPattern[slot]--;
        }
    }
    StepRevEase(&g_startRevs[s->m_driver->progress.slot]);
    SetSlotLevel(car, g_startRevs[s->m_driver->progress.slot].m_level);
}

// FUNCTION: 0x00105150
// Steering and throttle/brake for a car before a rolling start, from the speed its driver wants: the steering is the driver's angle
// as a share of the AI's lock, the pedals follow the speed difference, and a change of the throttle takes two seconds
// (m_pedalRampEnd). Speeds are in m/s: 8.9408 is 20 mph, 13.4112 is 30 mph.
void CPlayerCar::FollowSpeed()
{
    CVehicle *s = (CVehicle *)this;
    CRacer *d = s->m_driver;
    float steer = ClampF(d->progress.Driver().m_steerAngle * g_aiTuning.m_maxLock180XDegrees * -0.0055555557f, -1.0f, 1.0f);
    int st = m_powerslide;
    m_steer = steer;
    if (st != POWERSLIDE_RIGHT && st != POWERSLIDE_LEFT)
        m_powerslide = POWERSLIDE_OFF;
    float diff = s->m_driver->progress.Driver().m_desiredSpeed - m_speed;
    if (diff > 1.0f) {
        m_pedal = 1.0f;
        m_throttle = 1.0f;
        m_brake = 0.0f;
    } else if (0.0f - krBrakeSlowing > diff) {
        Brake(1.0f);
        if (8.9408f > s->m_driver->progress.Driver().m_desiredSpeed)
            s->m_brakingHard = true;
        return;
    } else {
        if (m_racer->progress.state != RACESTATE_ROLLING_START) {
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
    if (m_throttle != s->m_lastPedal) {
        if (m_throttle == 1.0f && 13.4112f > m_speed)
            s->m_pedalRampEnd = -1.0f;
        else
            s->m_pedalRampEnd = ramp * krBrakeRampTime + g_worldTime;
        ramp = 1.0f - ramp;
    }
    s->m_lastPedal = m_throttle;
    if (m_throttle == 1.0f) {
        m_throttle = ramp;
        m_pedal = ramp;
    } else {
        float v = 1.0f - ramp;
        m_throttle = v;
        m_pedal = v;
    }
}

// CRaceProgress::TookSlamWithin's body (0x198190), expanded in line by 0x105340: the last slam the racer took is less than
// `window` seconds old.
static __forceinline bool MarkedWithin(const CRaceProgress *p, float window)
{
    if (0.0f > p->racer->progress.slamsTaken.when)
        return false;
    if (p->racer->progress.time > window + p->racer->progress.slamsTaken.when)
        return false;
    return true;
}
// The racer that hit this one last, if that is less than `window` seconds ago.
static __forceinline CRacer *MetWithin(const CRaceProgress *p, float window)
{
    if (p->contactTime == -1.0f)
        return 0;
    if (p->time > window + p->contactTime)
        return 0;
    return p->contactRacer;
}

// Backing out after getting stuck: reverse for as long as m_reverseTime runs, then stop and drive on
// in first gear. The wheels are turned so that the nose comes round to the direction of the road.
static __forceinline void BackOutOfTrouble(CPlayerCar *self, CVehicle *car)
{
    car->m_reverseTime -= g_frameTime;
    if (car->m_reverseTime <= 0.0f) {
        car->m_reverseTime = 0.0f;
        if (kTenth > car->m_speed) {
            car->m_reverseTime = -1.0f;
            car->m_gearbox.m_gear = 1;
            car->m_gearbox.m_shifting = 1;
            car->m_gearbox.m_shiftTime = 0.35f;
            car->m_pedal = 0.0f;
            car->m_throttle = 0.0f;
            car->m_brake = 0.0f;
            return;
        }
        self->Brake(1.0f);
        car->m_brakingHard = true;
        return;
    }
    car->m_pedal = 0.0f;
    car->m_throttle = 0.0f;
    car->m_brake = 1.0f;                  // in reverse gear the brake pedal drives and the throttle brakes (see Brake)
    float roadToLeft = ClampedDotR(*(CVec4 *)self->m_matrix, car->m_racer->progress.RoadDirection());
    if (-0.1f > roadToLeft)
        car->m_steer = -1.0f;
    else
        car->m_steer = roadToLeft > kTenth ? 1.0f : 0.0f;
    return;
}

// The pedal settings must be written out in each case, `ramp` must be set in an else, the two "last met" tests must keep
// their two spellings, and the five redundant parentheses (`revving`, the 5 mph test, `ramp`, the krDriftOverSpeed test,
// the 13.4112f test) must stay: they decide the operand order of other sums.
// FUNCTION: 0x00105340
// Steering and throttle/brake for the AI-driven car in the race (DRIVESTAGE_RACING): backing out when it is stuck (m_reverseTime,
// m_stuckTime), the steering from the driver's angle (with another lock in a drift) and the pedals from the difference to the
// speed the driver wants, where a change of the throttle takes two seconds (m_pedalRampEnd). 2.2369363 turns m/s into mph,
// 9.549296 rad/s into rpm.
void CPlayerCar::GetRacingDrivingControls()
{
    static float g_hitSteerHoldFraction = 0.5f;       // 0x0041A4AC
    CPlayerCar *self = this;
    CVehicle *car = (CVehicle *)this;
    CRacer *drv = car->m_driver;
    bool attacking = drv->progress.Planner().m_attackMode != ATTACK_NONE && drv->progress.Planner().m_steering;
    bool revving = car->m_gearbox.m_limit <= (car->m_gearbox.m_engineSpeed * 9.549296f);
    if (car->m_reverseTime != -1.0f) {
        BackOutOfTrouble(this, car);
        return;
    }
    // Stuck: it wants to move but does not. After a second it backs out, for two seconds.
    if (!(krLowThrottle > drv->progress.positionSpread) || !(drv->progress.Driver().m_desiredSpeed > 0.0f) || !((car->m_speed * 2.2369363f) < 5.0f)) {
        car->m_stuckTime = -1.0f;
    } else if (car->m_stuckTime == -1.0f) {
        car->m_stuckTime = 1.0f;
    } else {
        car->m_stuckTime -= g_frameTime;
        if (car->m_stuckTime <= 0.0f) {
            car->m_reverseTime = 2.0f;
            car->m_stuckTime = -1.0f;
            car->m_gearbox.m_gear = -1;
            car->m_gearbox.m_shifting = 1;
            car->m_gearbox.m_shiftTime = 0.35f;
            car->m_pedal = 0.0f;
            car->m_throttle = 0.0f;
            car->m_brake = 0.0f;
            car->m_steer = 0.0f;
            return;
        }
    }
    // Steering: the driver's angle (degrees) as a share of the lock.
    float lock;
    if (drv->progress.Planner().m_wantsDrift && (drv->progress.Driver().m_driftRight || drv->progress.Driver().m_driftLeft))
        lock = drv->progress.Driver().m_steerAngle * g_aiTuning.m_driftMaxLock180XDegrees;
    else
        lock = drv->progress.Driver().m_steerAngle * g_aiTuning.m_maxLock180XDegrees;
    float steer = ClampF(lock * -0.0055555557f, -1.0f, 1.0f);
    drv = car->m_driver;
    CRacer *racer = car->m_racer;
    // Just hit by a player: easier to crash, and, unless m_difficultyType (EHitSteer) says otherwise, no control over the steering.
    if (drv->progress.Driver().m_difficultyType != HITSTEER_KEEPS) {
        CRaceProgress *progress = &racer->progress;
        CRacer *met;
        if (MarkedWithin(progress, car->m_hitTotalOutOfControlTime) && (met = MetWithin(progress, car->m_hitTotalOutOfControlTime)) != 0 &&
            met->progress.kind == RACERKIND_PLAYER) {
            car->m_crashResistance = 0.05f;
            switch (drv->progress.Driver().m_difficultyType) {
            case HITSTEER_WRONG_WAY:
                if (progress->TookSlamWithin(car->m_hitTotalOutOfControlTime * g_hitSteerHoldFraction)) {
                    steer = car->m_steer;
                } else {
                    // MATCH_VOLATILE: the sign must be read back from memory (also in aibehaviour.cpp 0x169E80 / 0x16A4E0).
                    MATCH_VOLATILE union { float f; unsigned u; } sign;
                    sign.f = steer;
                    sign.u = (sign.u & 0xBF800000u) | 0x3F800000u;
                    steer = 0.0f - sign.f;
                }
                break;
            case HITSTEER_FROZEN:
                steer = car->m_steer;
                break;
            }
        }
    } else {
        CRaceProgress *progress = &racer->progress;
        if (MarkedWithin(progress, car->m_hitTotalOutOfControlTime) && progress->contactTime != -1.0f &&
            !(progress->time > progress->contactTime + car->m_hitTotalOutOfControlTime) &&
            progress->contactRacer && progress->contactRacer->progress.kind == RACERKIND_PLAYER)
            car->m_crashResistance = kTenth;
    }
    car->m_steer = steer;
    // Pedals, from the difference to the speed the driver wants: throttle, brake (at 30 mph too much; not in an attack), or
    // neither, except with the engine at its limit. The gotos share the three ends: `braking`, `ramp` (the pedal comes in
    // over two seconds) and `done` (boost); written as blocks the pieces would come in another order.
    if (drv->progress.Planner().m_wantsDrift) {
        if (drv->progress.Driver().m_driftRight) {
            if (drv->progress.Driver().m_driftHeld) {
                car->m_powerslide = POWERSLIDE_RIGHT;
                car->m_steer = 1.0f;
            }
        } else if (drv->progress.Driver().m_driftLeft && drv->progress.Driver().m_driftHeld) {
            car->m_powerslide = POWERSLIDE_LEFT;
            car->m_steer = -1.0f;
        }
        float diff = drv->progress.Driver().m_desiredSpeed - car->m_speed;
        if (diff > 1.0f) {
            car->m_brake = 0.0f;
            car->m_pedal = 1.0f;
            car->m_throttle = 1.0f;
            goto ramp;
        }
        if ((0.0f - krDriftOverSpeed) > diff)
            goto braking;
        car->m_brake = 0.0f;
        if (!revving) {
            car->m_pedal = 0.0f;
            car->m_throttle = 0.0f;
        } else {
            car->m_pedal = 1.0f;
            car->m_throttle = 1.0f;
        }
        goto ramp;
    } else {
        int powerslide = car->m_powerslide;
        if (powerslide != POWERSLIDE_RIGHT && powerslide != POWERSLIDE_LEFT)
            car->m_powerslide = POWERSLIDE_OFF;
        float diff = drv->progress.Driver().m_desiredSpeed - car->m_speed;
        if (diff > 1.0f) {
            car->m_pedal = 1.0f;
            if (racer->progress.state == RACESTATE_ROLLING_START)
                goto ramp;
            car->m_brake = 0.0f;
            car->m_throttle = 1.0f;
            goto ramp;
        }
        if (!attacking && 0.0f - krBrakeAboveSpeed > diff)
            goto braking;
        if (!revving) {
            car->m_pedal = 0.0f;
            car->m_throttle = 0.0f;
            car->m_brake = 0.0f;
        } else {
            car->m_brake = 0.0f;
            car->m_pedal = 1.0f;
            car->m_throttle = 1.0f;
        }
        goto ramp;
    }
braking:
    self->Brake(1.0f);
    drv = car->m_driver;
    if (8.9408f > drv->progress.Driver().m_desiredSpeed)
        car->m_brakingHard = true;
tail:
    if (drv->progress.boostBar.m_boosting && !drv->progress.boostBar.m_locked)
        drv->progress.boostBar.m_boostRelease = true;
done:
    drv = car->m_driver;
    if (drv->progress.boostBar.m_boosting) {
        car->m_buttons = CARBUTTON_BOOST;
        car->m_brake = 0.0f;
        return;
    }
    car->m_buttons = 0;
    return;
ramp:
    {
        float ramp;
        if (car->m_pedalRampEnd > g_worldTime)
            ramp = 1.0f - ((car->m_pedalRampEnd - g_worldTime) * 0.5f);
        else
            ramp = 1.0f;
        if (car->m_throttle != car->m_lastPedal) {
            if ((car->m_throttle == 1.0f) && (13.4112f > car->m_speed))
                car->m_pedalRampEnd = -1.0f;
            else
                car->m_pedalRampEnd = ramp * krBrakeRampTime + g_worldTime;
            ramp = 1.0f - ramp;
        }
        car->m_lastPedal = car->m_throttle;
        if (car->m_throttle == 1.0f) {
            car->m_throttle = ramp;
            car->m_pedal = ramp;
        } else {
            car->m_throttle = 1.0f - ramp;
            car->m_pedal = 1.0f - ramp;
        }
    }
    if (drv->progress.Driver().m_boostHeld && car->m_gearbox.m_gear > 0) {
        if (!drv->progress.boostBar.m_boosting)
            drv->progress.boostBar.TryStart((CCarEntity *)self);
        goto done;
    }
    goto tail;
}

// FUNCTION: 0x00105aa0
// Sets the car to the speed its driver asks for, along the way it moves (or points, if it stands),
// with the engine speed and gear that go with it. Only on a surface that slopes by less than 30 degrees.
void CPlayerCar::SetSpeedAlongVelocity()
{
    if (!IsTouchingLevelSurface((CCarView *)this, true, 30.0f))
        return;
    float speed = ((CVehicle *)this)->m_driver->progress.Driver().m_matchedSpeed;
    CVec4 dir;
    dir = Velocity();
    if (LengthSq(dir) < kVec4ZeroLenSq)
        dir = m_matrix->row[2];
    else
        dir.Normalise();
    dir *= speed;
    ((CVehicle *)this)->SetVelocityRatios(dir);
    m_gearbox.m_engineSpeed = (m_gearbox.m_knee2 + m_gearbox.m_knee1) * 0.5f;
    m_gearbox.m_gear = m_gearbox.Select(m_gearbox.m_engineSpeed, 0.0f, m_speed, m_wheels[2].m_radius);
    m_gearbox.m_shiftUpDelay = -1.0f;
    m_gearbox.m_shiftDownDelay = 1.0f;
    m_gearbox.m_shiftTime = -1.0f;
    m_gearbox.m_shifting = 0;
}
// What GradePlayerDistance (0x105FC0) says about a car by its distance to the nearest local player. The shares are of the
// squared range within which a car has full physics.
struct CNearResult
{
    float nearShare;        // 0 at the end of the range, rising to 1 at half of it; 1 - nearShare is the driver's m_riskFade (ai/aiavoidance.h)
    float resistShare;      // 0 at 0.4 of the range, rising to 1 at 0.1 of it: how well the car resists a crash
    bool  fullPhysics;      // in the range: full physics
    bool  mayHit;           // in the inner half: may hit other cars
    bool  mayCrash;         // within 0.4: may crash
};
void __stdcall GradePlayerDistance(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best);

// The nearest local racer (squared distance into m_playerDistSq per racer) in whose loaded part of the world the car is.
// best and nearest must be the caller's locals, changed through the pointers.
static __forceinline void NearestRacer(CPlayerCar *car, CVehicle *vehicle, float *best, CRacer **nearest, int &i)
{
    vehicle->m_playerPlace = PLAYERPLACE_NONE;
    vehicle->m_distanceShare = 1.0f;
    for (i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        const CMatrix *place = car->m_matrix;
        CVec4 racerPos;
        racerPos = ((CB3PlayerCar *)racer)->GetPosition();
        CVec4 toRacer = Vec4Sub(racerPos, place->row[3]);
        float distSq = LengthSq(toRacer);
        vehicle->m_playerDistSq[i] = distSq;
        if (WorldSectionAt(&g_worldStreams[i], &car->m_matrix->row[3]) != -1 && distSq < *best) {
            *nearest = racer;
            *best = distSq;
        }
    }
}
// The nearest local racer, the section of its slot car (0xFF = no racer) and the grades of its distance in *out.
static __forceinline void FollowNearest(CPlayerCar *car, CVehicle *vehicle, CNearResult *out, float *best, CRacer **nearest, int &i)
{
    NearestRacer(car, vehicle, best, nearest, i);
    if (*nearest) {
        int stream = ((CVehicle *)g_slotCars[(*nearest)->progress.slot].car)->m_startStream;
        car->m_streamIndex = (signed char)stream;
        vehicle->m_streamSection = (signed char)WorldSectionAt(&g_worldStreams[(signed char)stream], &car->m_matrix->row[3]);
    } else {
        vehicle->m_streamSection = (signed char)0xFF;
    }
    GradePlayerDistance(car, out, *nearest, *best);
}

// FUNCTION: 0x00105bd0
// Decides how much of an AI car runs, by its distance to the nearest local player: near ones get the full physics
// (EnterFullPhysics), far ones only follow the road (LeaveFullPhysics); in between the parts of the car are switched off one by one.
// `out` must be used in place, without locals for its members.
void CPlayerCar::UpdateDetailLevel()
{
    CVehicle *s = (CVehicle *)this;
    CNearResult out;
    float best = FLT_MAX;
    CRacer *nearest = 0;
    int i;                              // must be one counter for both racer loops
    out.nearShare = 0.0f;
    out.resistShare = 0.0f;
    out.fullPhysics = false;
    out.mayHit = false;
    out.mayCrash = false;
    if (s->m_driver->progress.kind == RACERKIND_PLAYER) {
        if (s->m_driver->progress.watching) {
            FollowNearest(this, s, &out, &best, &nearest, i);
        } else {
            out.fullPhysics = true;
            out.mayHit = true;
            out.mayCrash = true;
            out.nearShare = 1.0f;
            out.resistShare = 1.0f;
        }
    } else {
        FollowNearest(this, s, &out, &best, &nearest, i);
    }
    if (s->m_driver->progress.tailgated)
        out.mayCrash = true;
    else if (s->m_driver->progress.crashProtected || !s->m_driver->progress.Behaviour().m_mayHitThings)
        out.mayCrash = false;
    s->m_driver->progress.crashProtected = false;
    if (out.fullPhysics) {
        s->m_driver->progress.Planner().Avoidance().m_riskFade = 1.0f - out.nearShare;
        s->m_driver->progress.Planner().m_ignoreAvoidSpeed = out.nearShare != 1.0f;
        s->m_crashResistance = out.resistShare * 0.97f + 0.03f;
    } else {
        s->m_driver->progress.Planner().Avoidance().m_riskFade = 0.0f;
        s->m_driver->progress.Planner().m_ignoreAvoidSpeed = true;
        s->m_crashResistance = 0.03f;
    }
    if (s->m_driver->progress.tailgated)
        s->m_crashResistance = 0.03f;
    if (!out.mayHit)
        m_collisionOff |= 2;
    if (s->m_aheadOfTime && out.fullPhysics)
        s->m_aheadOfTime = false;
    else if (!out.mayCrash)
        m_collisionOff |= 0x18;
    if (s->m_fullPhysics != out.fullPhysics) {
        if (out.fullPhysics)
            EnterFullPhysics();
        else
            LeaveFullPhysics();
    }
}

// Where the bands of distance end, as parts of the range.
static const float kNearBands[5] = { 0.0f, 0.1f, 0.4f, 0.5f, 1.0f };    // 0x0039A85C

// FUNCTION: 0x00105fc0
// Grades the squared distance to the nearest local racer against a squared range (140 m when already simulated in full,
// else 125 m), by the parts of kNearBands: see CNearResult. `band` is the band that the distance lies in. The range is chosen by
// whether the car is ahead of the player or behind, but the two pairs of ranges are the same.
void __stdcall GradePlayerDistance(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best)
{
    CONV_STACK(car);
    CVehicle *s = (CVehicle *)car;
    if (!nearest || s->m_streamSection == (signed char)0xFF)
        return;
    float range;
    if (s->m_driver->progress.RacerAhead(&nearest->progress))
        range = s->m_fullPhysics ? krNearRangeLongSq : krNearRangeShortSq;
    else
        range = s->m_fullPhysics ? krBehindLongSq : krBehindSimplePhysicsSq;
    if (best > range)
        return;
    out->fullPhysics = true;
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
        out->nearShare = 1.0f - ClampF((best - d[3]) / (d[4] - d[3]), 0.0f, 1.0f);
    if (band <= 2)
        out->mayHit = true;
    if (band <= 1) {
        out->resistShare = 1.0f - ClampF((best - d[1]) / (d[2] - d[1]), 0.0f, 1.0f);
        out->mayCrash = out->resistShare > 0.0f;
    }
}

void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (entitytable.cpp)

// FUNCTION: 0x00106150
// The car is too far from the players for the full physics: puts it back in one piece and clears its forces and contacts.
// The flags must be changed through a pointer, and the zero vectors stored through .v.
void CPlayerCar::LeaveFullPhysics()
{
    CVehicle *car = (CVehicle *)this;
    CB3CollidingBody *body = (CB3CollidingBody *)this;
    car->m_fullPhysics = false;
    if (car->m_crashed) {
        int slot = car->m_racerIndex;
        g_racerTimers[slot].timeLeft = -1.0f;
        ClearCrashingBodies((CEntityTable *)&g_carMgr, slot);
    } else if (g_session->mode->IsRoadRage()) {
        ((CEntityTable *)&g_carMgr)->ResetRacerSlot(car->m_driver->progress.slot);
    }
    ZeroForcesV();
    m_surface = 0;
    m_contactKind = CONTACTKIND_NONE;
    m_touching = 0;
    m_touchingCar = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_onGround = 0;
        m_wheels[i].m_surface = 0;
        m_wheels[i].m_skidState = WHEEL_ROLLS;
    }
    CVec4 *contactPoint = &body->m_contactPoint;
    unsigned char *flags = &m_collisionOff;
    *flags |= 0x1F;
    m_touching = 0;
    __m128 zero = _mm_setzero_ps();
    memset(contactPoint, 0, 0x60);
    body->m_contactSurface = 0;
    body->m_contactKind = CONTACTKIND_NONE;
    m_powerslide = POWERSLIDE_NONE;
    body->m_contactNormal.v = zero;
    body->m_hitStrength = 0.0f;
    CRacer *r = car->m_driver;
    contactPoint->v = zero;
    r->progress.DriveDir().v = zero;
    r->progress.LastDriveDir().v = zero;
}

// FUNCTION: 0x00106290
// The car comes near a player: places it on the road and starts its full physics at its speed. On a blocked node of the road
// it is only put back at a free one (CB3AICar::PutBackOnRoad), and the next frame tries again.
// The forces must be cleared with CPlayerCar::ZeroForcesV, not the base's ZeroForces.
void CPlayerCar::EnterFullPhysics()
{
    CVehicle *s = (CVehicle *)this;
    CRacer *racer = m_racer;
    if (racer->progress.roadSegment && (racer->progress.roadSegment->Node(racer->progress.roadNode)->m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
        CB3AICar::PutBackOnRoad((CB3AICar *)s->m_driver, g_raceState.roadDirection);
        return;
    }
    CRacer *d = s->m_driver;
    float speed;
    if (d->progress.Planner().m_cornerKind == CORNER_REAL && d->progress.Planner().m_cornerStage == CORNERSTAGE_APEX)
        speed = d->progress.Driver().m_roadTargetSpeed;
    else
        speed = m_speed;
    SetCarMatrix((CB3CollidingBody *)this, m_matrix);
    ZeroForcesV();
    if (ResetOnTrack(0, 0)) {
        SetForwardSpeed(speed);
        s->m_fullPhysics = true;
    }
}

// FUNCTION: 0x00106370
// Which local player this car is compared with, whether it is ahead of that player or behind, and how far away (0 at
// 40 m, 1 at about 140 m). IsAhead (0x194200) must be called as the member.
void CPlayerCar::UpdatePlayerPlace()
{
    CVehicle *f = (CVehicle *)this;
    CRacer *r = m_racer;
    if (r->progress.kind == RACERKIND_PLAYER) {
        f->m_playerPlace = PLAYERPLACE_OWN;
        f->m_distanceShare = 0.0f;
        f->m_comparedPlayer = (signed char)r->progress.playerIndex;
        f->m_behindPlayer = false;
        return;
    }
    if (g_raceState.numLocal == 1)
        f->m_comparedPlayer = 0;
    else
        f->m_comparedPlayer = r->progress.slot % 2;
    CRacer *other = g_raceState.numLocal ? &g_raceState.racerPool[f->m_comparedPlayer] : 0;
    if (f->m_driver->progress.IsAheadOf(&other->progress))
        f->m_playerPlace = PLAYERPLACE_AHEAD;
    else
        f->m_playerPlace = PLAYERPLACE_BEHIND;
    f->m_distanceShare = (f->m_playerDistSq[f->m_comparedPlayer] - krNearRangeInnerSq) * 5.5555556e-5f;
    f->m_distanceShare = ClampF(f->m_distanceShare, 0.0f, 1.0f);
    f->m_behindPlayer = f->m_playerPlace == PLAYERPLACE_BEHIND;
}

// ==== data this file owns ====
#include "core/startvalue.h"
float g_revPause[7];                                    // 0x00478934
CSlotRecord g_startRevs[6];                                // 0x00478950
int g_revsUntilNewPattern[6];                                      // 0x004789F8
CRandom g_slotRand;                                      // 0x00478A10
int g_revPattern[6];                                      // 0x00478A18
// ==== end of data ====
