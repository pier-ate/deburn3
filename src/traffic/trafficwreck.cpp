// A crashed traffic car (0x120800-0x121BC0): its frame step with the link between a truck and its trailer. Also the
// gearbox and engine of every car (CGearbox).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include <string.h>
#include "core/conv.h"
#include "core/random.h"
#include "traffic/carview.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "traffic/carbody.h"
#include "vehicle/poolcar.h"
#include "game/racers.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krTowRestLength     = 0.3f;
const float krFlippedCos        = -0.1736f;                             // cos 100 degrees
const float krAlignedCos        = 0.9848f;
const float krTowSpring         = 80000.0f;
const float krTowDamping        = 1000.0f;
const float krTowSlack          = 0.3f;
const float krTowBreakDistance  = 1.2f;
const float krTowMaxLift        = 1.0f;
const float krTowSpeedShare = 0.25f;

const float krTowBreakSq = krTowBreakDistance * krTowBreakDistance;     // 0x005A8094 1.44

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants376(float r) { return r * krTowRestLength + r * krFlippedCos + r * krTowSpring + r * krTowDamping; }

// Defined elsewhere: HitAtBoxPoint 0x1270D0 (vehicledamage.cpp), DoCrashBreakerBlast 0x115130 (entitytable.cpp).

struct CImpactBody;
float __stdcall ContactImpulse2(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel,
                            const CVec4 *n, float e, CVec4 *out);   // 0x0010F8D0 (contactimpulse.cpp)

// The probe vectors are 16-byte aligned 3-vectors (HitAtBoxPoint reads them as CVec4s), as in vehicledamage.cpp.
struct __declspec(align(16)) CVec3A : CVec3 { CVec3A(float a, float b, float c) : CVec3(a, b, c) {} };

// FUNCTION: 0x00120800
// The car blows up: a very hard hit on the roof crushes it, its parts break, and a shock wave hits what is near.
// `arg` is really a bool: a narrower blast, which only the crashbreaker pickup asks for (fx/crashpickups.cpp).
void CCarView::DoCrashBreaker(int arg)
{
    CVec3A dir(0.0f, -1.0f, 0.0f);
    CVec3A a(0.5f, 1.0f, 0.5f);
    HitAtBoxPoint(a, &dir, 100000.0f);
    DetachAll(0);
    DoCrashBreakerBlast(&g_carMgr, this, 0, *(bool *)&arg);
}

// This and the next two change the spin (m_angMomentum, angular momentum) of a truck and its trailer. This one turns the part
// about the up axis round; the next two turn the parts about the forward and side axes round at half strength.
// FUNCTION: 0x00120880
void DampYaw(CCarView *trailer, CCarView *truck)
{
    float d = trailer->m_matrix->row[1].Dot(trailer->m_angMomentum);
    CVec4 t = trailer->m_matrix->row[1] * d;
    t = t * 2.0f;
    trailer->m_angMomentum -= t;
    float e = truck->m_matrix->row[1].Dot(truck->m_angMomentum);
    CVec4 u = truck->m_matrix->row[1] * e;
    u = u * 2.0f;
    truck->m_angMomentum -= u;
}

// FUNCTION: 0x00120990
void DampRoll(CCarView *trailer, CCarView *truck)
{
    float d = trailer->m_matrix->row[2].Dot(trailer->m_angMomentum);
    CVec4 t = trailer->m_matrix->row[2] * d;
    t = t * 1.5f;
    trailer->m_angMomentum -= t;
    float e = truck->m_matrix->row[2].Dot(truck->m_angMomentum);
    CVec4 u = truck->m_matrix->row[2] * e;
    u = u * 1.5f;
    truck->m_angMomentum -= u;
}

// FUNCTION: 0x00120aa0
void DampPitch(CCarView *trailer, CCarView *truck)
{
    float d = trailer->m_matrix->row[0].Dot(trailer->m_angMomentum);
    CVec4 t = trailer->m_matrix->row[0] * d;
    t = t * 1.5f;
    trailer->m_angMomentum -= t;
    float e = truck->m_matrix->row[0].Dot(truck->m_angMomentum);
    CVec4 u = truck->m_matrix->row[0] * e;
    u = u * 1.5f;
    truck->m_angMomentum -= u;
}

// Copies the definition of a traffic car (which model, colour, lights and where it is) to the record of its wreck, when it
// crashes (InitCrashRecord 0x120BA0). It has nothing to do with the recording of a race, g_snapshot.
// FUNCTION: 0x00120ec0
void CopySnapshot(const SCarDefinition *src, SCarDefinition *dst)
{
    SCarDefinition &r = *dst;
    const SCarDefinition *p = src;
    r.m.row[0] = p->m.row[0];
    r.m.row[1] = p->m.row[1];
    r.m.row[2] = p->m.row[2];
    r.m.row[3] = p->m.row[3];
    for (int i = 0; i < 6; i++)                             // model to speed, as integers
        ((int *)&r.model)[i] = ((const int *)&p->model)[i];
    r.lights = p->lights;
    r.colour = p->colour;
    r.streamSection = p->streamSection;
    r.visible = p->visible;
    memcpy(r.light, p->light, sizeof(r.light));
}

// FUNCTION: 0x00120f30 ?PoolCarUpdate@@
// The per-frame update of a crashed traffic car (a pool car set up by InitCrashRecord 0x120BA0), slot 0 of
// CB3TrafficPhysics: keeps m_sectionLoaded in step with the section of the track it is in, and does nothing more while that one is
// not loaded. Otherwise it is kept awake, but rests (m_atRest) with its tow partner while that one's section is not loaded;
// pulls a trailer and its truck together by their hitch points or lets them go (ReleaseTowed 0x121400), then runs the wreck
// step 0x123000.
// Must call even the small vector operators (0x115C0, 0x13C60, 0x38BC0, 0x11570), so the body is under inline_depth(0),
// copy vectors with .v, and keep its locals (damp, spring, closing, force) and the two `if (!POOL->m_sectionLoaded)` tests.
#pragma inline_depth(0)
void __fastcall PoolCarUpdate(CCarView *self, int, float dt)
{
    CVehicle *car = (CVehicle *)self;
#define POOL ((CPoolCar *)car)
    if (!car->m_crashed)
        return;
    // must be two full conditions
    if (POOL->m_sectionLoaded && car->m_streamSection == -1) {
        POOL->m_sectionLoaded = 0;
        car->m_collisionOff |= 3;
        ClearContactState(0, (CPlayerCar *)car);
    } else if (!POOL->m_sectionLoaded && car->m_streamSection != -1) {
        POOL->m_sectionLoaded = 1;
        ResetForces(self);
    }
    if (!POOL->m_sectionLoaded) {
        car->m_collisionOff |= 3;
        ClearContactState(0, (CPlayerCar *)car);
    }
    if (!POOL->m_sectionLoaded)
        return;
    CVehicle *partner = (CVehicle *)POOL->m_towPartner;
    if (partner) {
        if (car->m_streamSection != -1 && partner->m_streamSection != -1) {
            car->m_atRest = 0;
            partner->m_atRest = 0;
        } else {
            car->m_atRest = 1;
            partner->m_atRest = 1;
        }
        if (!car->m_atRest || !((CVehicle *)POOL->m_towPartner)->m_atRest) {
            car->m_atRest = 0;
            ((CVehicle *)POOL->m_towPartner)->m_atRest = 0;
        }
    } else {
        car->m_atRest = car->m_streamSection == -1;
    }
    if (self->m_isTrailer == 1) {
        // The tow link, worked out by the trailer (self) for both. Its front hitch point is held up a little above
        // the truck's (other) by a spring; sideways the two are moved together, half of the way each.
        CVec4 imp;
        imp.x = 0.0f;
        imp.y = 0.0f;
        imp.z = 0.0f;
        const SCarPartModel *hitch = POOL->m_ownDef.model;
        CVec4 a;
        bool byRearHitch;                   // a trailer without a front hitch point: no spring
        if (hitch->pointCounts[CAR_POINTS_FRONT_HITCH] == 1) {
            a.v = hitch->pointLists[CAR_POINTS_FRONT_HITCH]->pos.v;
            byRearHitch = false;
        } else {
            a.v = hitch->pointLists[CAR_POINTS_REAR_HITCH]->pos.v;
            byRearHitch = true;
        }
        CCarView *other = self->m_towed;
        CVec4 b;
        b.v = ((CPoolCar *)other)->m_ownDef.model->pointLists[CAR_POINTS_REAR_HITCH]->pos.v;
        CVec4 pb, pa, va, vb;               // hitch points and their velocities, in the world
        CVec4 j;                            // the impulse that would stop them drawing apart; worked out, but not used
        pb.v = TransformPoint(*other->m_matrix, b).v;
        pa.v = TransformPoint(*self->m_matrix, a).v;
        va.v = ((CPlayerCar *)self)->VelocityAt(&pa).v;
        vb.v = ((CPlayerCar *)other)->VelocityAt(&pb).v;
        float lift;                         // how far its hitch point is above the truck's
        if (!byRearHitch) {
            lift = pa.y - (pb.y + 0.5f);
            float damp = va.y / dt * -1000.0f;
            float spring = (lift - krTowSlack) * -80000.0f;
            imp.y = damp + spring;
            ((CCarEntity *)self)->ApplyForce(imp, pa);
        } else {
            lift = pa.y - pb.y;
        }
        CVec4 diff;
        diff.v = _mm_sub_ps(pa.v, pb.v);
        if (!IsNearZero(diff)) {
            CVec4 n;
            n.v = diff.v;
            n.Normalise();
            CVec4 closing;
            closing.v = _mm_sub_ps(vb.v, va.v);
            ContactImpulse2((CImpactBody *)self, (CImpactBody *)other, &pa, &pb, &closing, &n, 0.0f, &j);
            j.v = (-j).v;
            j.y = 0.0f;
            diff *= 0.5f;
            diff.y = 0.0f;
            // m_force[4] is the push-out: the distance the car is moved by, not a force.
            other->m_force[4].v = _mm_add_ps(other->m_force[4].v, diff.v);
            diff.v = (-diff).v;
            CVec4 &force = self->m_force[4];
            force.v = _mm_add_ps(force.v, diff.v);
            if (5.0f > self->m_speed && ((CVehicle *)POOL->m_towPartner)->m_speed > 5.0f) {
                CVec4 v = self->m_direction;
                v *= 5.0f;
                ((CVehicle *)self)->SetVelocity(v);
            }
        }
        // Folded together (more than 100 degrees between the ways they point) or tilted against each other: turns the spin
        // round. At 120 degrees the link breaks, and when the hitch points are too far apart (the squared distance here is
        // that of half the way) or too far one above the other.
        float facing = self->m_matrix->row[2].Dot(other->m_matrix->row[2]);
        if (krFlippedCos > facing)  // must be read by name (0x0039B3E8)
            DampYaw(self, other);
        if (!byRearHitch && -0.5f > facing)
            self->ReleaseTowed();
        if (krAlignedCos > self->m_matrix->row[1].Dot(other->m_matrix->row[1])) {
            DampPitch(self, other);
            DampRoll(self, other);
        }
        if (LengthSq(diff) > krTowBreakSq)
            self->ReleaseTowed();
        else {
            float absLift = lift;           // the body of Abs (core/maths.h), which must be written out here
            __asm fld absLift
            __asm fabs
            __asm fstp absLift
            if (absLift > krTowMaxLift)
                self->ReleaseTowed();
        }
    }
    car->CrashStep(dt);
#undef POOL
}
#pragma inline_depth()

// FUNCTION: 0x001213a0 ?ReleaseCrashed@CB3TrafficPhysics@@QAEXXZ
void CB3TrafficPhysics::ReleaseCrashed()
{
    StopCrashingSlot();
}

// FUNCTION: 0x001213b0 ?StopCrashing@CB3TrafficPhysics@@QAEXXZ
void CB3TrafficPhysics::StopCrashing()
{
    if (m_armed)
        ((CB3VehiclePhysics *)this)->Reset();
}

// Drops the forces and impulses collected so far. A car whose section of the track is not loaded also loses its contacts and
// takes no part in collisions this frame (m_collisionOff).
// FUNCTION: 0x001213c0
void ResetForces(CCarView *car)
{
    bool was = car->m_sectionLoaded != 0;
    car->m_force[0].v = _mm_setzero_ps();
    car->m_force[1].v = _mm_setzero_ps();
    car->m_force[2].v = _mm_setzero_ps();
    car->m_force[3].v = _mm_setzero_ps();
    car->m_force[4].v = _mm_setzero_ps();
    if (!was) {
        car->m_collisionOff |= 3;
        ClearContactState(0, (CPlayerCar *)car);
    }
}

// FUNCTION: 0x00121400
// Cuts the link between a truck and its trailer. The car it is called for keeps at least a quarter of the other one's speed.
void CCarView::ReleaseTowed()
{
    m_isTrailer = 0;
    if (m_towed) {
        float speed = m_towed->m_speed * krTowSpeedShare;
        if (speed > m_speed) {
            CVec4 v = m_direction;
            v *= speed;
            ((CVehicle *)this)->SetVelocity(v);
        }
        m_towed->m_towed = 0;
        m_towed = 0;
    }
}

// Resets the gearbox and counts the forward gears.
// FUNCTION: 0x001214a0
bool CGearbox::Init(CCarView *owner)
{
    ClearState();
    m_count = 0;
    while (m_ratio[m_count] > 0.0f && m_count < 6)
        m_count++;
    ClearState();
    m_shiftDownDelay = 0.0f;
    m_shiftUpDelay = 0.0f;
    m_owner = owner;
    return true;
}

extern float g_breakerRandScale;        // 0x0054F46C
// CRandom::Float with the result read back from r->a, as Step (0x121560) must do it. g_breakerRandScale must not be read
// through a reference, or 0x183140 and 0x184BE0 change.
static __forceinline float RandStep(CRandom *r)
{
    r->a = (r->a << 16) + (r->a >> 16);
    r->a += r->b;
    r->b += r->a;
    return (float)(unsigned)r->a * g_breakerRandScale;
}

// FUNCTION: 0x00121560
// Engine and gearbox for one frame: changes gear, moves the engine speed towards what the wheels turn it at (with the
// rev limiter, and some jitter when idling), and returns the drive force. `pedal` is the throttle less the brake, so the
// force can be negative; `wheel` is the speed of rotation of the faster back wheel; boost gives more revs, and a kick that is
// strongest when the boost starts and is gone after m_boostRange seconds (while the boost bar is locked it stays at full
// strength).
// Speeds of rotation are in rad/s; 0.10471976 turns rpm into that, 2.2369363 m/s into mph.
// `target`, the engine speed that goes with the wheels', must be made in two statements, products must have the parameter first,
// and the cases must keep their order.
float CGearbox::Step(float pedal, float wheel, int boost, int onGrid)
{
    float &revCur = m_currentMaxRpm;
    const float &revMax = m_maxRpm;
    if (boost && pedal < 0.9f)          // boost drives the car even without the throttle
        pedal = 0.9f;
    int gear = m_gear;
    if (gear == 1 && wheel < 0.0f)      // wheels that turn backwards in first gear pull the engine down at once
        wheel *= 100.0f;
    float target = wheel;
    target *= (m_final * m_ratio[gear - 1]);
    float idle = m_idle * 0.10471976f;
    float down = m_down * 0.10471976f;
    float shiftUp = m_limit * 0.10471976f;
    if (gear == 0)                      // neutral: the pedal alone sets it
        target = pedal * (revCur * 0.10471976f);
    // Change gear. A change takes 0.35 s (one up with boost 0.1 s), and until it is done the engine pulls with a tenth of the pedal.
    // Down: below the lower speed with less than half throttle, or below 3/4 of it in any case. Up: above the upper one while
    // the wheels grip. After a change up it waits 1 s (0.1 s with boost) before one down, and after one down 1 s before one up.
    if (m_shifting != 0) {
        float t = m_shiftTime - g_frameTime;
        m_shiftTime = t;
        if (t <= 0.0f)
            m_shifting = 0;
        else
            pedal *= 0.1f;
    } else {
        if (m_manual == 0) {
            m_shiftDownDelay -= g_frameTime;
            float hold = m_shiftUpDelay - g_frameTime;
            m_shiftUpDelay = hold;
            if ((target < down && gear > 1 && pedal < 0.5f) || (target < down * 0.75f && gear > 1)) {
                if (m_shiftDownDelay <= 0.0f) {
                    m_gear = gear - 1;
                    m_shiftTime = 0.35f;
                    m_shifting = 1;
                    m_shiftUpDelay = 1.0f;
                }
            } else if (shiftUp < target && gear > 0 && gear < m_count && m_wheelsSlipping == 0 && hold <= 0.0f) {
                target = wheel * (m_final * m_ratio[gear - 1]);     // still the old gear: the value it already has
                m_gear = gear + 1;
                m_shifting = 1;
                if (boost) {
                    m_shiftTime = 0.1f;
                    m_shiftDownDelay = 0.1f;
                } else {
                    m_shiftTime = 0.35f;
                    m_shiftDownDelay = 1.0f;
                }
            }
        }
    }
    gear = m_gear;
    // The rev limit: lower in reverse, 10% higher with boost, 5% higher with a manual gearbox.
    float limit = revCur * 0.10471976f;
    if (gear == -1)
        limit *= 0.8f;
    else if (gear != 0) {
        if (boost)
            limit *= 1.1f;
        else if (m_manual != 0)
            limit *= 1.05f;
    }
    float load;
    // The engine speed: at the limit it is cut back and the engine brakes (a negative pedal); else it follows `target` by at most
    // `maxRise` and `maxFall` a frame.
    if (m_engineSpeed >= limit - 0.001f) {
        // For as long as it stays there the limit itself lies lower by a random amount: up to 10% in neutral, else 70 to 120
        // rpm. This makes the revs flutter at the limiter.
        if (revCur == revMax && !boost) {
            if (gear == 0)
                revCur = revMax - m_random.Float() * revMax * 0.1f;
            else
                revCur = (revMax - m_random.Float() * 50.0f) - 70.0f;
        }
        m_engineSpeed -= 20.0f;
        pedal = (target / limit) * -1.0f;
        if (pedal > 0.0f)
            pedal = 0.0f;
    } else {
        revCur = revMax;
        float maxRise, maxFall;
        if (gear == 0) {
            // In neutral a high-revving engine answers about twice as fast, and the revs waver by 3% to either side.
            if (revMax < 6000.0f) {
                maxRise = 22.5f;
                maxFall = 9.6f;
            } else {
                maxRise = 45.0f;
                maxFall = 16.0f;
            }
            float r = RandStep(&m_random);
            target = (r * 0.06f + 0.97f) * target;
        } else {
            maxFall = 8.0f;
            maxRise = boost ? 45.0f : 15.0f;
        }
        if (maxRise + m_engineSpeed < target)
            m_engineSpeed = maxRise + m_engineSpeed;
        else if (target < m_engineSpeed - maxFall)
            m_engineSpeed = m_engineSpeed - maxFall;
        else
            m_engineSpeed = target;
        // Idling, or almost standing: the revs waver above the idle speed, and without the throttle the gear is taken out.
        float mph = m_owner->m_speed * 2.2369363f;
        if (m_engineSpeed < idle || mph < 1.0f) {
            static float g_engineIdleTune[2] = { 16.0f, 0.1f };     // 0x0041A4F8 (.data): idle jitter, idle margin
            if (m_engineSpeed <= idle + g_engineIdleTune[1]) {
                float r = RandStep(&m_random);
                m_engineSpeed = r * g_engineIdleTune[0] + idle;
            }
            if (pedal <= 0.0f && (m_gear == 1 || m_gear == -1 || m_manual != 0)) {
                m_gear = 0;
                m_shifting = 1;
                m_shiftTime = 0.035f;
            }
        }
    }
    // How much of its torque the engine gives at this speed: from 1/2 at rest up to all of it at the first knee, all of it to
    // the second, then down to 3/4 at the limit.
    if (m_engineSpeed < m_knee1)
        load = (m_engineSpeed / m_knee1 + 1.0f) * 0.5f;
    else if (m_knee2 < m_engineSpeed)
        load = ((limit - m_engineSpeed) / (limit - m_knee2)) * 0.25f + 0.75f;
    else
        load = 1.0f;
    if (onGrid)                         // the race has not started yet
        load = 2.0f;
    if (m_gear == -1)
        load = (limit - m_engineSpeed) / limit;
    if (boost) {
        CCarView *car = m_owner;
        if (car->m_speed * 2.2369363f < car->m_maxSpeedInBoost) {
            CRaceProgress *state = &car->m_racer->progress;
            float gap = state->time - state->boostBar.m_startTime;
            if (state->boostBar.m_locked)
                load = m_boost + 1.0f;
            else if (gap < m_boostRange)
                load = (1.0f - gap / m_boostRange) * m_boost + 1.0f;
        }
    }
    // The force, with 5% of jitter to either side.
    float r = RandStep(&m_random);
    return (r * 0.1f + 0.95f) * m_ratio[m_gear - 1] * m_torque * m_final * load * pedal;
}

// FUNCTION: 0x00121b50
// The lowest gear that keeps the engine below the speed for changing up (m_limit) at this speed of the car, and the engine speed
// there in m_engineSpeed. (sic) When only the top gear is left, the loop ends before it works that one's engine speed out, and
// stores the one for the gear below. The callers (0x105AA0, 0x1204C0) store the gear. a and b are not used.
int CGearbox::Select(float a, float b, float speed, MATCH_VOLATILE float radius)   // MATCH_VOLATILE: must be read again in the else
{
    float limit = m_limit * 0.10471976f;
    float wheelSpin = speed / *(const float *)&radius;      // must be a plain read
    int gear = 1;
    float engineSpeed;
    if (m_count > 1) {
        for (; gear < m_count; gear++) {
            engineSpeed = wheelSpin * (m_ratio[gear - 1] * m_final);
            if (!(limit < engineSpeed))
                break;
        }
    } else {
        engineSpeed = radius;       // the radius of the wheels: makes no sense, but no car has a single gear
    }
    m_engineSpeed = engineSpeed;
    return gear;
}
