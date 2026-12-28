// The loose props a crash knocks over (virtual function table 0x3B1120): start, air drag, contacts with the ground. Also
// a copy of the suspension and wheel step of a car (SuspensionStep) that nothing here calls.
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
#include "core/rdataconst.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
#include "audio/soundmgr.h"
#include "score/scoreshadow.h"
#include "debug/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/surfaces.h"
#include "vehicle/entitytable.h"
#include "traffic/carbody.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krPropMinY        = -2.0f;
const float krPropMinSlope    = -1.0f;
const float krPropLifeTime    = 10.0f;
const float krPropMassPerArea = 200.0f;
const float krPropMaxSpin     = 5.0f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants374(float r) { return r * krPropMinY + r * krPropMinSlope; }
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "vehicle/playercar.h"
#include "game/eventrequest.h"
#include "race/placement.h"
#include "vehicle/carstate.h"
#include "fx/fxtypes.h"
#include "race/playerflow.h"
#include "game/input.h"
#include "audio/sound3d.h"
#include "vehicle/carcontrols.h"
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"
#include "vehicle/carentity.h"
#include "app/appstate.h"

// What 0x11A330 reads of the car: speed, the velocity direction (+0xC0), the spin (+0xD0) and the
// impulse accumulators.
struct CDragView
{
    char    pad000[0xBC];
    float   m_speed;                       // +0xBC speed
    CVec4   m_direction;                       // +0xC0 velocity direction
    CVec4   m_angVelocity;                       // +0xD0 spin
    char    padE0[0xF0 - 0xE0];
    CVec4   m_impulse;                  // +0xF0
    CVec4   m_angImpulse;               // +0x100
    char    pad110[0x204 - 0x110];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x216 - 0x208];
    char    m_streamSection;                      // +0x216 section, -1 = none
};

// A cross product as a macro: LookAt (0x11A720) is compiled with inline_depth(0), so that CVec4::Normalise (0x11640)
// stays a call there, and an inline function would become a call too.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

// ---- 0x119F40: resets one 0x780-byte slot record (the 0x20-entry array walked by 0x110280) ----
// The two work areas inside the record: the prop's own contact list (+0x230) and its hull (+0x570).
struct CPropContacts                      // a contact list (vehicle/contactstore.h) with room for 8 triangles
{
    int   m_head;                       // +0x00 number of contacts (-1 = not gathered)
    char *m_triList;                    // +0x04 = m_tris
    char *m_idList;                     // +0x08 = m_ids
    char  pad0c[4];
    char  m_tris[8][0x60];              // +0x10
    char  m_ids[0x20];                  // +0x310
};
typedef char CheckSize_CPropContacts[sizeof(CPropContacts) == 0x330 ? 1 : -1];
struct CPropHull                      // a CHull (vehicle/collisionhull.h) with the arrays of a box behind it
{
    char *m_tris;                       // +0x00 = m_triStore
    char *m_planes;                     // +0x04 = m_planeStore
    char *m_verts;                      // +0x08 = m_vertStore
    char *m_edges;                      // +0x0C = m_edgeStore
    char *m_10;                         // +0x10 = m_store10
    char  m_counts[8];                  // +0x14
    char  m_triStore[0x40 - 0x1C];      // +0x1C
    char  m_planeStore[0x100 - 0x40];   // +0x40
    char  m_vertStore[0x180 - 0x100];   // +0x100
    char  m_edgeStore[0x1A4 - 0x180];   // +0x180
    char  m_store10[0x210 - 0x1A4];     // +0x1A4
};
typedef char CheckSize_CPropHull[sizeof(CPropHull) == 0x210 ? 1 : -1];
// A prop of the track that a crash has knocked loose (0x780 bytes, 32 of them in the car manager). Nothing to do with the rumble
// of the pads.
struct CLooseProp
{
    char         pad000[0x200];
    void        *m_contacts;                 // +0x200
    void        *m_matrix;                 // +0x204
    char         pad208[0x215 - 0x208];
    char         m_driverKind;                 // +0x215
    char         pad216[0x220 - 0x216];
    int          m_prop;                 // +0x220
    float        m_endTime;                 // +0x224
    char         pad228[0x230 - 0x228];
    CPropContacts  m_contactBuffer;                 // +0x230
    CVec4        m_anchor;              // +0x560 where the triangles were gathered, w = the radius
    CPropHull  m_hullStorage;                 // +0x570
};
#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0
bool __stdcall PrepareCollidingBody(CLooseProp *s);     // 0x00109270 (rigidbody.cpp)

// ---- 0x11A020: CCrashObj::Init ----
// What Init touches of the object (the class itself has a vtable; surfaces.h).
struct CCrashObjView
{
    char         pad000[0x1CC];
    float        m_boundRadius;                 // +0x1CC |vec[0]|
    CVec4        m_boxMax;                 // +0x1D0 vec[0]
    CVec4        m_boxMin;                 // +0x1E0 vec[1]
    float        m_mass;                 // +0x1F0
    float        m_comHeight;                 // +0x1F4
    char         pad1f8[0x200 - 0x1F8];
    CPropContacts *m_contacts;                 // +0x200
    CMatrix     *m_matrix;                 // +0x204 the model matrix
    CPropHull *m_hull;                 // +0x208
    char         m_hullReady;           // +0x20C
    char         pad20d[0x220 - 0x20D];
    unsigned    *m_prop;                 // +0x220
    float        m_endTime;                 // +0x224
    char         pad228[0x230 - 0x228];
    CPropContacts  m_contactBuffer;                 // +0x230
    char         pad560[0x570 - 0x230 - sizeof(CPropContacts)];
    CPropHull  m_hullStorage;                 // +0x570
};

// The box set-up of Init. Must be a helper, or MakeBox changes.
static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}
#include "traffic/carview.h"

// ---- SuspensionStep and its helpers ----
struct CImpulseBody;
float __stdcall ContactImpulse(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);
#include "physics/partfx.h"         // CPartDyn / CPartFx (the part-damage object at +0xCC4 +0x300), AddHit
#include "render/water.h"           // NormaliseLook 0x40AE0
// The sine as a polynomial: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). `x` must be a reference here.
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// The same for the steering angle, which must go through a vector member (0x124C3B; also in 0x1792F0 and 0x117520).
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
#include "core/vec4init.h"
extern CVec4F g_debrisScaleA;           // 0x0040AF40 (also declared in src/physics/partdamage.cpp)
extern CVec4F g_debrisScaleB;           // 0x0040AF50
// ImpactVehicleDeform (0x12FA40, src/physics/partdamage.cpp), statement for statement, as expanded in SuspensionStep:
// applies one hit of strength `dist` at `at` to the parts of a car.
static __forceinline void SpawnDebrisPieceInl(SCarDamage *damage, int c, CPartDyn *D, CVehicle *car, SCarDefinition *def, unsigned __int64 id,
                                              int two, int one, const CVec4 *at, const CVec4 *dir, float dist, bool one2)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = D->m_owner->model;
    if (!D->m_model)
        return;
    if (0.0f >= dist)
        return;
    if (D->m_fragile && one == 2)
        return;
    CVec4 d;
    d.v = dir->v;
    d.Normalise();
    if (dist < 1500.0f && d.y > 0.9f) {
        d *= dist;
        d.y = 0.0f;
        dist = d.Length();
        if (IsNearZero(dist))
            return;
        d.Normalise();
    }
    float length = def->model->anchorA.z - def->model->anchorB.z;
    if (c >= 6 && c <= 10) {
        D->m_weightClass = 3;
    } else {
        if (length > 5.5f)
            D->m_weightClass = 1;
        else
            D->m_weightClass = 0;
        if (id == 0x7704283867D5A000ui64 || id == 0x7704283867FCB000ui64 || id == 0x770428386823C000ui64
            || id == 0x7704283866EE2E00ui64 || id == 0x790798FBA1422A00ui64)
            D->m_weightClass = 1;
        else if (id == 0x77042838671E0800ui64)
            D->m_weightClass = 2;
    }
    D->m_hitterType = two;
    D->m_hitKind = one;
    D->m_hitStrength = dist;
    D->m_car = car;
    D->m_carId = id;
    D->m_188 = 0;
    // Case 1 and default do the same, but must both be written out.
    switch (D->m_weightClass) {
    case 1:
        D->m_hitStrength *= 0.00015625f;
        break;
    case 2:
        D->m_hitStrength *= 0.00020833334f;
        break;
    case 0:
        D->m_hitStrength *= 0.0003125f;
        break;
    default:
        D->m_hitStrength *= 0.00015625f;
        break;
    }
    if (D->m_fragile)
        D->m_hitStrength *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->m_owner;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    NormaliseLook(&inv);
    D->m_hitPos = TransformPoint(inv, *at);
    *(CVec4 *)D->m_hitDir = TransformDirection(inv, d);
    for (int i = 0; i < D->m_owner->model->numParts; i++)
        D->m_wearBefore[i] = D->m_pose->partWear[i];
    if (D->m_hitStrength > 5.0f)
        D->WearByHit(D->m_hitStrength);
    CVec4 *hd = (CVec4 *)D->m_hitDir;
    if (D->IsRoofHit()) {
        D->m_hitStrength = D->m_damageScale * D->m_hitStrength;
    } else {
        float mag17c = D->m_hitStrength;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (D->m_fragile)       // must be two statements, not one with ?:
            *hd *= g_debrisScaleB;
        else
            *hd *= g_debrisScaleA;
        if (1.52587890625e-05f > D->m_hitStrength)      // 1/65536 (0x384208)
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (D->m_model->canDeform) {
            ((CPartFx *)D)->NearestParts(&D->m_hitPos, (char *)&D->m_nearestPartA, (char *)&D->m_nearestPartB, &D->m_nearestDist);
            D->ClearOpposedHit(D->m_nearestPartA);
            D->ClearOpposedHit(D->m_nearestPartB);
        }
    }
    if (D->m_damageScale <= 1.0f)
        D->m_damageScale = 3.0f;
    D->m_hitStrength *= 0.0125f;
    D->m_hitStrength = ClampF(D->m_hitStrength, 0.0f, 1.0f);
    D->m_fullHitStrength = D->m_hitStrength;
    if (!one2) {
        float lim = g_frameTime * 20.0f;
        if (D->m_hitStrength > lim) {
            AddHit(D->m_hitDir, D, &D->m_hitPos, D->m_hitStrength - lim);
            D->m_hitStrength = lim;
        }
    }
    D->WorkInHit();
}
// The body of UpdateSuspension: one step of a car's suspension and wheels.
// First loop: the spring and damper force of every wheel on the ground, its push out of the ground if the spring is
// fully pressed, and the drag of a wreck's tyres; a wheel in the air drops. Then the landing impulses, shared over the
// wheels that hit. Last loop: turns the wheels and builds their matrices (steering, spin, mirrored on the right side).
__forceinline void CVehicle::SuspensionStep(float dt)
{
// The wheel must be indexed at every use, without a pointer that steps along.
#define WHEEL (m_wheels[w])
#define y0 (WHEEL.m_lastRideHeight)
#define y1 (WHEEL.m_rideHeight)
#define pos (WHEEL.m_pos)
    int w;                              // must be one counter for all three wheel loops
    int hits = 0;
    CVec4 sumN;
    sumN.x = 0.0f;
    sumN.y = 0.0f;
    sumN.z = 0.0f;
    int pen = 0;
    CVec4 zAxis;                        // the state-2 wheel tilt axis
    zAxis.x = 0.0f;
    zAxis.y = 0.0f;
    zAxis.z = 1.0f;
    CVec4 imp[6];                       // one per wheel, up to six (see CollideWheels)
    CVec4 lp;                           // the wheel mount, lifted to the spring's top (both loops)
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // ONLY-MATCHING: the ?: does nothing
    for (w = 0; w < m_numWheels; w++) {
        CVec4 &nrm = WHEEL.m_contactNormal;
        WHEEL.m_bump = 0;
        WHEEL.m_landed = 0;
        if (m_damage->wheelState[w] == 3)
            continue;
        float rest = WHEEL.m_restHeight;
        float k, travel, damp;
        if (w < 2) {
            k = m_stiffnessFront;
            travel = m_travelFront;
            damp = m_dampingFront;
        } else {
            travel = m_travelRear;
            k = m_stiffnessRear;
            damp = m_dampingRear;
        }
        if (WHEEL.m_onGround) {
            int doImp = 0;
            WHEEL.m_bump = 0;
            if (y1 - y0 > 0.12f)
                WHEEL.m_bump = 1;
            float comp = rest - y1;
            if (travel * 0.25f > comp) {
                float p = travel * 0.25f - comp;
                comp = travel * 0.25f;
                y1 = rest - travel * 0.25f;
                if (m_speed > 1.0f || !m_crashed)
                    doImp = 1;
                if (p > 0.001f) {
                    lp = nrm * p;       // must reuse lp
                    sumN = Vec4Add(sumN, lp);
                    pen++;
                }
            } else if (m_crashed && comp > travel * 0.75f) {
                comp = travel * 0.75f;
            }
            float x = comp - travel;
            float dy = y1 - y0;
            float vel;
            if (g_graphicsManager.m_pal50)
                vel = dy / (dt * 1.2f);
            else
                vel = dy / dt;
            y0 = y1;
            float ycur = y0;
            {
                lp.v = m_wheelMounts[w]->row[3].v;
                lp.y = ycur;
                pos = TransformPoint(*m_matrix, lp);
            }
            float F = (0.0f - x * k) + vel * damp;
            CVec4 f = nrm * F;
            if (m_crashed) {
                // 0x1242E5: a wreck's spring gives way when deeply compressed: above half of the usable travel
                // (0.75 * travel) the force is scaled by (1 - t) * 2.
                float t = comp / (travel * 0.75f);
                if (t > 0.5f)
                    f *= (1.0f - t) * 2.0f;
            }
            m_impulse = Vec4Add(m_impulse, f);
            CVec4 tq;
            ((CCarEntity *)this)->TorqueAt(tq, pos, f);
            m_angImpulse = Vec4Add(m_angImpulse, tq);
            WHEEL.m_landed = 0;
            if (doImp) {
                CVec4 v;
                v.v = ((CPlayerCar *)this)->VelocityAt(&pos).v;
                // The impulse is along the car's up axis, not along the wheel's contact normal.
                float j = ContactImpulse((CImpulseBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    WHEEL.m_landed = 1;
                    hits++;
                    // 0x1243DB: a crashed player car's hard landing on a front wheel damages its parts.
                    if (m_crashed && m_driverKind == 1 && w < 2 && j > 2000.0f) {
                        CgsID id = m_racer->progress.CarId();
                        SpawnDebrisPieceInl(m_damage, 0, (CPartDyn *)&m_damage->fx, this, m_def, id, 2, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // 0x1248EA: the wreck's tyre friction. A crashed car (+0x210) whose wheels are not all gone
            // (+0x116B clear) and that is moving faster than 0.1 gets, per wheel on the ground, an impulse against its
            // direction of travel at the wheel's contact point (+0x830): -0.75 * mass * wheels * (|lateral| + 1),
            // halved for a car not driven (+0x215 not 1..3) unless the damage block's +0x101B is set.
            char st2 = m_driverKind;
            bool drv = st2 == 1 || st2 == 2 || st2 == 3;
            if (m_crashed && !m_crashSteering) {
                WHEEL.m_skidState = 5;
                if (m_speed > 0.1f) {
                    CVec4 *cp = &WHEEL.m_contactPoint;
                    CVec4 dirv;
                    dirv.v = ((CPlayerCar *)this)->VelocityAt(cp).v;
                    dirv.Normalise();
                    float lat = dirv.Dot(m_matrix->row[0]);
                    // Must be worked out in double, with float constants.
                    float s = (float)((fabs(lat) + 1.0f) * m_mass * (int)m_numWheels * -0.75f);
                    dirv *= s;
                    if (!drv && !m_damage->deformed)
                        dirv *= 0.5f;
                    ((CCarEntity *)this)->ApplyImpulse(dirv, *cp);
                }
            }
        } else {
            float maxd = travel * 0.75f;
            y0 = rest - maxd;
            float fr = ClampF(1.0f - travel / (rest - y0), 0.0f, 1.0f);
            float lo = travel * 0.25f;
            y0 = y0 - fr * k * dt * dt * dt;
            float d = rest - y0;
            if (lo > d)
                y0 = rest - lo;
            else if (d > travel * 0.75f)
                y0 = rest - travel * 0.75f;     // must not use maxd
            lp.v = m_wheelMounts[w]->row[3].v;
            lp.y = y0;
            pos = TransformPoint(*m_matrix, lp);
        }
    }
    if (pen > 0)
        m_pushOut = Vec4Add(m_pushOut, sumN * (1.0f / (float)pen));
    if (hits > 0) {
        CVec4 upr;
        upr.v = m_matrix->row[1].v;
        float d = m_force.Dot(upr);
        upr *= d;
        m_force -= upr;
        for (w = 0; w < 4; w++) {
            CVec4 &force = imp[w];          // must be declared first
            CWheelRec *wheel = &m_wheels[w];
            if (wheel->m_landed) {
                force *= 1.0f / (float)hits;
                ((CCarEntity *)this)->ApplyForce(force, wheel->m_pos);
            }
        }
    }
    float s = SteerSin(m_steerAngle * -0.017453292f);
    float cs = Sqrt(MaxF(0.0f, 1.0f - s * s));
    for (w = 0; w < m_numWheels; w++) {
        if (m_damage->wheelState[w] == 3)
            continue;
        char st = m_driverKind;
        bool driven = st == 1 || st == 2 || st == 3;
        if (m_crashed || !driven) {
            WHEEL.m_spinRate *= 0.99f;
            if (WHEEL.m_onGround)
                WHEEL.m_spinRate *= 0.8f;
        }
        WHEEL.m_spinAngle += dt * WHEEL.m_spinRate;
        float a = WHEEL.m_spinAngle;
        if (a > 628.31854f)
            WHEEL.m_spinAngle = a - 628.31854f;
        else if (-628.31854f > a)
            WHEEL.m_spinAngle = a + 628.31854f;
        float r = WHEEL.m_spinAngle;
        r = r - (float)(int)(r * 0.15915494f) * 6.2831855f;
        if (r > 3.1415927f)
            r -= 6.2831855f;
        float sa = WheelSinPoly(r);
        float ca = MaxF(0.0f, 1.0f - sa * sa);
        ca = Sqrt(ca);
        if (fabs(r) > 1.5707964f)
            ca *= -1.0f;
        float sy = s, cy = 1.0f;
        if (w < 2)
            cy = cs;
        else
            sy = 0.0f;
        CMatrix *wm = m_wheelMounts[w];
        CVec4 sc;
        if (w & 1) {                    // the right wheels are mirrored; each arm must set the whole vector
            sc.x = WHEEL.m_scaleX;
            sc.y = WHEEL.m_scaleY;
            sc.z = 0.0f - WHEEL.m_scaleY;
        } else {
            sc.x = WHEEL.m_scaleX;
            sc.y = WHEEL.m_scaleY;
            sc.z = WHEEL.m_scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // must be written through row pointers
        CVec4 *r1 = &wm->row[1];
        CVec4 *r2 = &wm->row[2];
        r0->x = cy;
        r0->y = 0.0f;
        r0->z = sy;
        r1->x = 0.0f - sy * sa;
        r1->y = ca;
        r1->z = cy * sa;
        r2->x = 0.0f - sy * ca;
        r2->y = 0.0f - sa;
        r2->z = cy * ca;
        *(int *)&wm->row[3].y = *(int *)&WHEEL.m_lastRideHeight;    // copied as an integer
        // 0x124F53: a state-2 (broken) wheel is tilted 20 degrees about z.
        if (m_damage->wheelState[w] == 2) {
            CMatrix rot;
            rot = CMatrix::Rotation(zAxis, 20.0f);
            *wm = rot * *wm;
        }
        t.row[0].v = g_vecX.v;
        t.row[1].v = g_vecY.v;
        t.row[2].v = g_vecZ.v;
        t.row[3].v = g_vecOrigin.v;
        t.row[0].x = sc.x;
        t.row[1].y = sc.y;
        t.row[2].z = sc.z;
        CMatrix scaled = t * *wm;
        *wm = scaled;
        *(int *)&m_damage->wheelSpinRate[w] = *(int *)&WHEEL.m_spinRate;
    }
#undef WHEEL
#undef y0
#undef y1
#undef pos
}
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
#include "vehicle/crashprops.h"

// FUNCTION: 0x00119f40
// Initialises a prop object: a cleared rigid body of kind 6, no cue, no life time, an empty contact list of its own, and
// the box hull pointed at the tables inside the object.
void ConstructProp(CLooseProp *s)
{
    s->m_driverKind = 0;
    s->m_matrix = 0;
    s->m_contacts = &g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    PrepareCollidingBody(s);
    s->m_prop = 0;
    s->m_driverKind = 6;
    s->m_endTime = -1.0f;
    CPropContacts *a = &s->m_contactBuffer;
    memset(a, 0, sizeof(CPropContacts));
    memset(&s->m_anchor, 0, sizeof(s->m_anchor));
    CPropHull *b = &s->m_hullStorage;
    memset(b, 0, sizeof(CPropHull));
    b->m_planes = b->m_planeStore;
    b->m_tris = b->m_triStore;
    b->m_verts = b->m_vertStore;
    b->m_edges = b->m_edgeStore;
    b->m_10 = b->m_store10;
    a->m_head = 0;
    a->m_triList = a->m_tris[0];
    a->m_idList = a->m_ids;
    s->m_contactBuffer.m_head = -1;
    s->m_contacts = a;
}

// FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z
// Turns a prop into a loose object: model = its matrix (moved in place from now on), vec = the two corners of its box,
// cue = the prop's own flags. Works out its mass from the ground area, lets it live for 10 seconds, and throws it off
// at random. Each random component must be scaled and shifted in two statements.
bool CCrashObj::Init(const CMatrix *model, const float *vec, unsigned *cue)
{
    CCrashObjView *o = (CCrashObjView *)this;
    PrepareCollidingBody((CLooseProp *)this);
    CMatrix m;
    m.row[0] = model->row[0];
    m.row[1] = model->row[1];
    m.row[2] = model->row[2];
    m.row[3] = model->row[3];
    o->m_prop = cue;
    o->m_matrix = (CMatrix *)model;
    SetCarMatrix((CB3CollidingBody *)this, model);
    ((CMatrix *)model)->row[0].w = m.row[0].w;
    ((CMatrix *)model)->row[1].w = m.row[1].w;
    ((CMatrix *)model)->row[2].w = m.row[2].w;
    ((CMatrix *)model)->row[3].w = m.row[3].w;
    CPropHull *b = &o->m_hullStorage;
    o->m_hull = b;
    const CVec4 *v = (const CVec4 *)vec;
    o->m_boxMax = v[0];
    o->m_boxMin = v[1];
    o->m_boundRadius = v[0].Length();
    b->m_planes = b->m_planeStore;
    b->m_tris = b->m_triStore;
    b->m_verts = b->m_vertStore;
    b->m_edges = b->m_edgeStore;
    b->m_10 = b->m_store10;
    o->m_hullReady = 1;
    CrashMakeBox((CHull *)b, v);
    o->m_mass = MaxF((o->m_boxMax.x - o->m_boxMin.x) * (o->m_boxMax.z - o->m_boxMin.z) * krPropMassPerArea, 100.0f);
    ((CVehicle *)this)->SetRealisticMomentsOfInertia();
    o->m_endTime = g_worldTime + krPropLifeTime;
    CPropContacts *a = &o->m_contactBuffer;
    a->m_head = -1;
    o->m_contacts = a;
    CPropContacts *p = o->m_contacts;
    p->m_head = 0;
    p->m_triList = p->m_tris[0];
    p->m_idList = p->m_ids;
    CRandom &rng = *(CRandom *)g_crashActionDirector;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.x -= 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.y *= 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.z -= 0.5f;
    float t = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * krPropMaxSpin;
    vel *= t;
    ((CVehicle *)this)->SetVelocity(vel);
    float top = o->m_boxMax.y;
    o->m_comHeight = top - (top - o->m_boxMin.y) * 0.5f;
    return true;
}

// FUNCTION: 0x0011a330
// One step of a loose prop (a = the frame time, as its bits): air drag on its speed and spin, then the rigid-body step.
// The w parts of the matrix rows are kept.
void CVehicle::UpdateProp(int a)
{
    CDragView *c = (CDragView *)this;
    if (c->m_streamSection == -1)
        return;
    CMatrix *m = c->m_matrix;
    CMatrix saved;
    saved = *m;
    float drag = c->m_speed * c->m_speed * -1.0f;
    c->m_impulse += c->m_direction * drag;
    float spin = c->m_angVelocity.Length() * -2.0f;
    c->m_angImpulse += c->m_angVelocity * spin;
    ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(*(float *)&a);     // the base's slot 0
    m->row[0].w = saved.row[0].w;
    m->row[1].w = saved.row[1].w;
    m->row[2].w = saved.row[2].w;
    m->row[3].w = saved.row[3].w;
}

// FUNCTION: 0x0011a470
void CVehicle::ClearTarget()
{
    m_prop = 0;
    m_endTime = -1.0f;
}

// FUNCTION: 0x0011a490 ?CollidePropWithWorld@CVehicle@@
// Keeps the contact triangles around a prop: while it stays inside the anchor radius they are kept,
// otherwise the anchor moves to it and the triangles are gathered again (into the scratch list at
// 0x5A3AA0, the saved list receives a copy when it fits). Then the contacts are handled (0x109EA0). When the prop comes
// back onto the track after a time off it, its forces are cleared first.
void CVehicle::CollidePropWithWorld()
{
    int section = m_streamSection;
    CContactList *saved = m_contacts;
    CLooseProp *prop = (CLooseProp *)this;
    int &head = prop->m_contactBuffer.m_head;
    CVec4 &anchor = prop->m_anchor;
    float &radius = m_boundRadius;
    if (head != -1) {
        CVec4 pos = m_matrix->row[3];
        float dist = Vec4Sub(anchor, pos).Length();
        if (radius + dist > anchor.w)
            prop->m_contactBuffer.m_head = -1;
    }
    if (prop->m_contactBuffer.m_head == -1) {
        CVec4 pos = m_matrix->row[3];
        anchor.x = pos.x;
        anchor.y = pos.y;
        anchor.z = pos.z;
        float nw = radius + g_propAnchorPad;
        float old = m_boundRadius;
        radius = anchor.w = nw;
        m_contacts = (CContactList *)&g_contactStore;
        g_contactStore.m_count = 0;
        g_contactStore.m_triList = g_contactStoreTris;
        g_contactStore.m_idList = g_contactStoreIds;
        ((CB3CollidingBody *)this)->CollectSurfaces();
        int n = m_contacts->count;
        if (n <= 12) {
            saved->count = n;
            memcpy(saved->tris, m_contacts->tris, n * 64);
            memcpy(saved->ids, m_contacts->ids, saved->count * 2);
        }
        radius = old;
    } else {
        const CMatrix *m = m_matrix;    // must be the matrix, not its last row
        m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m->row[3]);
        if ((void *)g_session == (void *)&g_game.crashSetup2P && m_streamSection == -1) {
            m_streamIndex = 1 - m_streamIndex;
            m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m->row[3]);
        }
    }
    if (section == -1) {
        if (m_streamSection == -1)
            return;
        m_impulse = CVec4(_mm_setzero_ps());
        m_angImpulse = CVec4(_mm_setzero_ps());
        m_force = CVec4(_mm_setzero_ps());
        m_torque = CVec4(_mm_setzero_ps());
        m_pushOut = CVec4(_mm_setzero_ps());
    }
    if (m_streamSection != -1)
        ((CVehicleBaseView *)this)->CVehicleBaseView::CollideWithWorld();     // the base's slot 4
}

#pragma inline_depth(0)
// FUNCTION: 0x0011a720
// A rotation matrix from two axes: `fwd` becomes row 1 and `up` row 2, in spite of their names.
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix m;
    m.row[1].v = fwd.v;
    m.row[2].v = up.v;
    CROSS(m.row[0].v, m.row[1].v, m.row[2].v);
    m.row[0].Normalise();
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    return m;
}
#pragma inline_depth()
