// What happens to a wrecked car: the kicks of a crash (FireAirRam), the ramps that a car gets as faces of its own to crash over
// (ApplyRamp, ApplyCrashRamp), breaking off its parts, wheels and load, the start and end of being a wreck (Arm, Reset), the
// friction of its wheels while it still steers, and the swing of a broken part on its hinge.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krWreckGravity  = -20.0f;                                   // no reader found
const float krWreckDragLow  = 0.25f;                                    // no reader found
const float krWreckDragHigh = 0.75f;                                    // no reader found
const float krWreckSink     = -3.0f;                                    // no reader found

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krPartBroken = 1000.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krPartEpsilon   = 0.001f;                                   // no reader found
const float krPartWear      = 0.05f;                                    // no reader found
const float krPartSpin      = 0.3f;                                     // no reader found
const float krMinSpeedShare = 0.5f;
const float krPartReach     = 0.12f;                                    // no reader found
const float krPartFlip      = -1.0f;                                    // no reader found
const float krPartLift      = 0.25f;                                    // no reader found
const float krPartSpeed     = 30.0f;                                    // no reader found
const float krHalfEdge      = 0.5f;
const float krHalfPoint     = 0.5f;

#include "core/vec4init.h"
extern const CVec4F kPartAxisX(1.0f, 0.0f, 0.0f, 0.0f);                 // 0x0040ADE0
extern const CVec4F kPartAxisY(0.0f, 1.0f, 0.0f, 0.0f);                 // 0x0040ADF0
extern const CVec4F kPartAxisZ(0.0f, 0.0f, 1.0f, 0.0f);                 // 0x0040AE00

extern const float krPartRipOffLimit   = krPartBroken - 1.0f;             // 0x005A80C8 999 (start-up 0x2BA780; read by 0x123000)
extern const float krSettleSpinSpeed = krHalfPoint * krHalfPoint;       // 0x005A80B8 0.25, squared (start-up 0x2BA7A0; read by 0x123000)

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants378(float r) { return r * krWreckGravity + r * krWreckDragLow + r * krWreckDragHigh + r * krWreckSink + r * krPartEpsilon + r * krPartWear + r * krPartSpin + r * krPartReach + r * krPartFlip + r * krPartLift + r * krPartSpeed + r * krTwoPi + r * krOneOverTwoPi; }
#include "hud/playercars.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/carbody.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/eventdata.h"
#include "core/matrix.h"                    // TransformPointsInline
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall
CMatrix MakeMatrix(const CVec4 &up, const CVec4 &pos, const CVec4 &fwd);

// A cross product as a macro: 0x125790 is compiled with inline_depth(0), so that CVec4::Normalise (0x11640) stays a
// call there, and an inline function would become a call too.
#define CROSS(r, a, b)                              \
    { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);   \
      __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);   \
      __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);     \
      __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);     \
      (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }
void __stdcall PartIntegrate(char *rec, float dt);      // 0x00122270 (traffic/carbody.cpp)

// A triangle of a ramp: three corners and a unit normal.
struct SRampPlane { CVec4 a, b, c, n; };         // 0x40
// The car as ApplyRamp and ApplyCrashRamp write it: the triangles of a ramp that only this car can touch (CVehicle::m_hullFaces),
// and which of the two kinds of ramp they are. The car's contact with the world (CarGatherContacts, CacheWorldTriangles in
// vehicle/playercarphysics.cpp) takes them as part of the track.
struct SRampPlanes
{
    char      pad[0x11D0];
    SRampPlane pl[6];                            // +0x11D0
    bool      m_rampFacesOn;                     // +0x1350 the first four, from ApplyRamp
    bool      m_crashRampFacesOn;                // +0x1351 all six, from ApplyCrashRamp
};

extern const float g_k3B1A20[];         // 0x003B1A20  0.707f
#define kSqrtHalf g_k3B1A20[0]

// One triangle of ApplyCrashRamp from its corners, with its normal unit((P - Q) x (P - R)).
#define RAMP_TRI(dst, P, Q, R)                  \
    {                                           \
        __m128 pp = (P).v;                      \
        __m128 tb = _mm_sub_ps(pp, (R).v);      \
        __m128 ta = _mm_sub_ps(pp, (Q).v);      \
        __m128 cr;                              \
        CROSS(cr, ta, tb);                      \
        CVec4 tn;                               \
        tn.v = cr;                              \
        tn.Normalise();                         \
        (dst).a.v = pp;                         \
        (dst).b.v = (Q).v;                      \
        (dst).c.v = (R).v;                      \
        (dst).n.v = tn.v;                       \
    }

// Only the normal of such a triangle.
#define RAMP_NORM(n, P, Q, R)                   \
    {                                           \
        __m128 pp = (P).v;                      \
        __m128 tb = _mm_sub_ps(pp, (R).v);      \
        __m128 ta = _mm_sub_ps(pp, (Q).v);      \
        __m128 cr;                              \
        CROSS(cr, ta, tb);                      \
        (n).v = cr;                             \
        (n).Normalise();                        \
    }

// DetachPart must call AddBodyPart through this wrapper, or BindMgrObj (0x1069C0) changes. 0x123000 has one of its own
// (CrashFindWheel in playercarphysics.cpp).
static __forceinline CCarView *DetachFindPart(CCarView *car, int part)
{
    return AddBodyPart(&g_carMgr, car, part, 1);
}

// The sound of the part coming off. DetachPart must call it through this wrapper, or 0x14FE60 changes.
static __forceinline void DetachSound(int part, CCarView *other)
{
    g_trackAudio.PlayPartRemove(part, &other->m_matrix->row[3], 100.0f);
}

#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/carentity.h"
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 world clock
#include "core/maths.h"
#include "vehicle/playercar.h"

// A dot product stored straight into the caller's variable.
static __forceinline void DotTo(float &out, const CVec4 &a, const CVec4 &b)
{
    __m128 p = _mm_mul_ps(a.v, b.v);
    __m128 y = _mm_shuffle_ps(p, p, 0x39);
    __m128 z = _mm_shuffle_ps(y, y, 0x39);
    _mm_store_ss(&out, _mm_add_ss(_mm_add_ss(p, y), z));
}
#include "cg1/intersection.h"
#include "vehicle/crashdirector.h"
#include "render/viewrender.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp), degrees
#include "vehicle/collisionhull.h"
// Tuning values at the end of carbody.cpp. Not const in the original.
extern float g_crashPartBounce;         // 0x003EBF6C (0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (3)
extern float g_crashPartVelDamp;        // 0x003EBF74 (40)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (0.98)
extern float g_crashWheelLever;         // 0x003EBF84 (0.1)

// 0x000FF270 is CMatrix::Orthonormalise (core/matrix.h; src/net/networkplayer.cpp).
extern CVec4F g_gravity4;               // 0x0040A8A0 (0, -20, 0, 0) (networkcarphysics.cpp)

// UpdateHingedPart must play the sound through this wrapper, or 0x14FC80 changes.
static __forceinline void PartBangSound(const CVec4 *pos, float volume)
{
    g_trackAudio.PlayLargePartRemove(pos, volume);
}

// FUNCTION: 0x00125100 ?FireAirRamWithDirection@CSlotCar@@
// The kick that throws a car up or aside: an impulse dir * 10 * mass * scale at a point of its box picked by the flags
// (ERamFlag): the right or left side, the front or the rear (scale x1.2), and 0.8 of the roof's height when it is upside down.
// RAM_LIFT and RAM_PUSH move the car, all others only turn it (ApplyImpulse, then the impulse sum is put back). Asks for smoke
// and fire under the car (not with the three upper flags), notes in the damage block which of the two it was and when (ramKick,
// for DoRamSmoke and CrashStep), and plays the sound.
void CSlotCar::FireAirRamWithDirection(int flags, float scale, void *dirp)
{
    // Tuning values; must not be const, and must stand in front of the scale they multiply.
    static float g_crashKickScale = 10.0f;      // 0x0041A504
    static float g_crashKickLong = 1.2f;        // 0x0041A500
    CVehicle *c = (CVehicle *)this;
    const CVec4 *m = c->m_matrix->row;
    const CVec4 &dir = *(const CVec4 *)dirp;
    CVec4 pt;
    CVec4 kick;                         // ramKick's first three numbers: 0, 1, 0 with smoke and fire, 1, 0, 0 without
    pt.v = m[3].v;
    if (flags & RAM_RIGHT)              // m[0] points to the left
        pt = Vec4Add(pt, m[0] * (0.0f - c->m_boxMax.x));
    else if (flags & RAM_LEFT)
        pt = Vec4Add(pt, m[0] * (0.0f - c->m_boxMin.x));
    if (!(flags & (RAM_FRONT | RAM_FRONT_QUIET))) {
        if (flags & (RAM_REAR | RAM_REAR_QUIET)) {
            pt = Vec4Add(pt, m[2] * c->m_boxMin.z);
            scale = g_crashKickLong * scale;
        }
    } else {
        pt = Vec4Add(pt, m[2] * c->m_boxMax.z);
        scale = g_crashKickLong * scale;
    }
    if (0.0f > m[1].y)
        pt = Vec4Add(pt, m[1] * c->m_boxMax.y * 0.8f);
    CVec4 iv = dir * g_crashKickScale * c->m_mass * scale;
    CVec4 imp;                          // must be a copy for ApplyImpulse; the plain add uses iv
    imp.v = iv.v;
    if (!(flags & (RAM_FRONT_QUIET | RAM_REAR_QUIET | RAM_PUSH))) {
        kick.x = 0.0f;
        kick.y = 1.0f;
        c->m_damage->pending |= DAMAGEFX_RAM_SMOKE | DAMAGEFX_RAM_FIRE;
    } else {
        kick.x = 1.0f;
        kick.y = 0.0f;
    }
    kick.z = 0.0f;
    if (!(flags & (RAM_LIFT | RAM_PUSH))) {
        CVec4 saved;
        saved.v = c->m_impulse.v;
        ((CCarEntity *)c)->ApplyImpulse(imp, pt);
        c->m_impulse.v = saved.v;
    } else {
        CCarEntity *e = (CCarEntity *)c;
        e->m_impulse = Vec4Add(e->m_impulse, iv);
    }
    float *out = c->m_damage->ramKick;
    out[0] = kick.x;
    out[1] = kick.y;
    out[2] = kick.z;
    c->m_damage->ramKick[3] = g_worldTime;
    bool isLocal = (unsigned char)c->m_driverKind == DRIVERKIND_LOCAL;
    c->m_atRest = 0;
    g_trackAudio.PlayAirRam((const CVec3f *)&pt, scale, isLocal);
}

// FUNCTION: 0x00125380
// The kick along one of the car's own axes: to its left (RAM_FRONT_QUIET, RAM_REAR_QUIET: the car spins; a negative scale kicks
// to the right), forward (RAM_PUSH) or up.
void CCarView::FireAirRam(int flags, float scale, int unused)
{
    CONV_STACK(unused);
    char *axis = (char *)m_matrix;      // a row of the matrix
    if ((flags & (RAM_FRONT_QUIET | RAM_REAR_QUIET)) == 0) {
        if (flags & RAM_PUSH)
            axis += 0x20;
        else
            axis += 0x10;
    }
    ((CSlotCar *)this)->FireAirRamWithDirection(flags, scale, axis);
}

// FUNCTION: 0x001253c0
// Breaks the first part of each type from 0 to 6 and all the wheels. The wheels go to PART_DETACHED (broken, still hanging)
// at once, and the parts too with `now`; without, they only get enough wear to break.
void CCarView::DetachAll(bool now)
{
    for (int type = 0; type < 7; type++) {
        SCarPartModel *layout = m_def->model;
        int part = -1;
        for (int i = 0; i < layout->numParts; i++) {
            if (type == layout->partType[i]) {
                part = i;
                break;
            }
        }
        if (part >= 0) {
            if (now) {
                unsigned char *state = &m_damage->partState[part];
                if (*state == PART_ATTACHED || *state == PART_LOOSE)
                    *state = PART_DETACHED;
            } else {
                m_damage->partWear[part] = krPartBroken;
            }
        }
    }
    for (int i = 0; i < m_numWheels; i++) {
        unsigned char *state = &m_damage->wheelState[i];
        if (*state == PART_ATTACHED || *state == PART_LOOSE)
            *state = PART_DETACHED;
        if (!now)
            m_damage->wheelWear[i] = 2.0f;
    }
}

// FUNCTION: 0x00125490
// Gives the car a ramp of its own to crash over, at the place of the car that it hit (StartRaceCarCrashing, crashdirector.cpp): a half
// cone of four triangles round point p, bulging towards n, with the height q->y at p, the half width q->x and the length q->z.
// The caller takes the other car's height for the first and its whole width for both others.
// The normals of the last three triangles are worked out with the second corner of the first one (pl[0].b), not with their own,
// so they are not at right angles to their triangles. Probably a mistake of the original.
// Each corner must be worked out in its own block with its own copies of the factors, the corners must be one array, and
// 0.707 must be read as kSqrtHalf each time.
void CCarView::ApplyRamp(const CVec4 *q, CVec4 *p, const CVec4 *n)
{
    CONV_STACK(p); CONV_STACK(n);
    SRampPlanes *box = (SRampPlanes *)this;
    CVec4 s = Vec4Cross(g_vecUp, *n);
    CVec4 corner[6];
    {
        float y = q->y;
        CVec4 side = Vec4Cross(*n, s);
        corner[0].v = _mm_add_ps(p->v, _mm_mul_ps(side.v, _mm_load1_ps(&y)));
    }
    {
        float x = q->x;
        corner[1].v = _mm_sub_ps(p->v, _mm_mul_ps(s.v, _mm_load1_ps(&x)));
    }
    {
        float z = q->z, x = q->x;
        float kx = kSqrtHalf, kz = kSqrtHalf;
        corner[2].v = _mm_add_ps(_mm_sub_ps(p->v, _mm_mul_ps(_mm_mul_ps(s.v, _mm_load1_ps(&x)), _mm_load1_ps(&kx))),
                                 _mm_mul_ps(_mm_mul_ps(n->v, _mm_load1_ps(&z)), _mm_load1_ps(&kz)));
    }
    {
        float z = q->z;
        corner[3].v = _mm_add_ps(p->v, _mm_mul_ps(n->v, _mm_load1_ps(&z)));
    }
    {
        float z = q->z, x = q->x;
        float kz = kSqrtHalf, kx = kSqrtHalf;
        corner[4].v = _mm_add_ps(_mm_add_ps(p->v, _mm_mul_ps(_mm_mul_ps(s.v, _mm_load1_ps(&x)), _mm_load1_ps(&kx))),
                                 _mm_mul_ps(_mm_mul_ps(n->v, _mm_load1_ps(&z)), _mm_load1_ps(&kz)));
    }
    {
        float x = q->x;
        corner[5].v = _mm_add_ps(p->v, _mm_mul_ps(s.v, _mm_load1_ps(&x)));
    }
    box->pl[0].a = corner[0]; box->pl[0].b = corner[1]; box->pl[0].c = corner[2];
    box->pl[1].a = corner[0]; box->pl[1].b = corner[2]; box->pl[1].c = corner[3];
    box->pl[2].a = corner[0]; box->pl[2].b = corner[3]; box->pl[2].c = corner[4];
    box->pl[3].a = corner[0]; box->pl[3].b = corner[4]; box->pl[3].c = corner[5];
    for (int i = 0; i < 4; i++) {
        SRampPlane &pl = box->pl[i];
        pl.n = Vec4Cross(Vec4Sub(pl.c, box->pl[0].b), Vec4Sub(pl.a, box->pl[0].b));
        pl.n.Normalise();
    }
    box->m_rampFacesOn = true;
}

#pragma inline_depth(0)
// FUNCTION: 0x00125790
// Gives the car the faces of a crash ramp that stands on the road near it (CB3CrashRamp::Update, fx/crashramps.cpp): six triangles
// from the ramp's corners (ch: CB3CrashRamp::m_points, 0..3 on the ground, 4 and 5 raised at one end) and its axes (target). The
// first two are the slope, then the two sides, then the high end; `flag` chooses along which diagonal the slope is split.
void __stdcall ApplyCrashRamp(bool flag, CB3CrashRamp *ch, CSlotCar *car, void *target)
{
    CVec4 *v = (CVec4 *)ch;             // the corners
    CVec4 *t = (CVec4 *)target;         // the axes
    SRampPlanes *box = (SRampPlanes *)car;
    CVec4 n2, p2;
    if (flag) {
        RAMP_TRI(box->pl[0], v[5], v[2], v[4]);
        RAMP_NORM(n2, v[5], v[3], v[2]);
        p2.v = v[5].v;
    } else {
        RAMP_TRI(box->pl[0], v[4], v[5], v[3]);
        RAMP_NORM(n2, v[4], v[3], v[2]);
        p2.v = v[4].v;
    }
    box->pl[1].a.v = p2.v;
    box->pl[1].b.v = v[3].v;
    box->pl[1].c.v = v[2].v;
    box->pl[1].n.v = n2.v;
    box->pl[2].a.v = v[4].v;
    box->pl[2].b.v = v[2].v;
    box->pl[2].c.v = v[0].v;
    float neg = -1.0f;
    {
        CVec4 nv;
        nv.v = _mm_mul_ps(t[0].v, _mm_load1_ps(&neg));
        box->pl[2].n.v = nv.v;          // must go through nv
    }
    box->pl[2].n.Normalise();
    box->pl[3].a.v = v[5].v;
    box->pl[3].b.v = v[3].v;
    box->pl[3].c.v = v[1].v;
    box->pl[3].n.v = t[0].v;
    box->pl[3].n.Normalise();
    box->pl[4].a.v = v[5].v;
    box->pl[4].b.v = v[1].v;
    box->pl[4].c.v = v[0].v;
    box->pl[4].n.v = t[2].v;
    box->pl[4].n.Normalise();
    box->pl[5].a.v = v[5].v;
    box->pl[5].b.v = v[0].v;
    box->pl[5].c.v = v[4].v;
    box->pl[5].n.v = t[2].v;
    box->pl[5].n.Normalise();
    box->m_crashRampFacesOn = true;
}
#pragma inline_depth()

// FUNCTION: 0x00125a50
// Turns a detached part into an object of its own that flies off, with a sound. If there is no free object, the part
// stays "detached" and is tried again.
void __stdcall DetachPart(CCarEntity *car, int part)
{
    unsigned char *state = &CarDamage(car)->partState[part];
    if (*state == PART_DETACHED) {
        *state = PART_FLYING;
        CCarView *other = DetachFindPart((CCarView *)car, part);
        if (!other) {
            CarDamage(car)->partState[part] = PART_DETACHED;
            return;
        }
        other->StartLoosePart();
        DetachSound(part, other);
    }
}

// FUNCTION: 0x00125ac0
// Throws off the pieces of the car's load (LOOSEPART_PAYLOAD), once, as far as there are free objects for them.
void CCarView::ReleasePayload()
{
    if (!m_damage->payloadDropped && m_damage->payload) {
        m_damage->payloadDropped = 1;
        for (int i = 0; i < m_damage->payload->count; i++) {
            CCarView *piece = AddBodyPart(&g_carMgr, this, i, 2);
            if (!piece)
                break;
            piece->StartLoosePart();
        }
    }
}

// FUNCTION: 0x00125b30
// Marks the car as crashed by racer `racer`; if that is a local player whose crash is being recorded, their flow record
// counts the car and, unless it is a racer's car itself, takes it into its list. Remembers the height the crash started at.
void CB3VehiclePhysics::Arm(char racer, int)
{
    if (!m_crashed) {
        m_racerIndex = racer;
        m_crashed = true;
        m_atRest = false;
        if (g_flowRecords[0].m_active && racer == g_flowRecords[0].m_slot) {
            g_flowRecords[0].m_numCrashed++;
            if (m_driverKind != DRIVERKIND_LOCAL && m_driverKind != DRIVERKIND_AI && m_driverKind != DRIVERKIND_NETWORK)
                g_flowRecords[0].AddCollidingBody((CCarEntity *)this);
        }
        if (g_flowRecords[1].m_active && m_racerIndex == g_flowRecords[1].m_slot) {
            g_flowRecords[1].m_numCrashed++;
            if (m_driverKind != DRIVERKIND_LOCAL && m_driverKind != DRIVERKIND_AI && m_driverKind != DRIVERKIND_NETWORK)
                g_flowRecords[1].AddCollidingBody((CCarEntity *)this);
        }
        m_crashSteering = 0;
        m_crashStartHeight = m_matrix->row[3].y;
    }
}

// FUNCTION: 0x00125bf0
// Resets the car: the rest heights of the front and rear wheels, the damage, the hull (an undented copy of the model's), the
// speeds of the swinging parts. The part loop must step `b` and `i` together.
void CB3VehiclePhysics::Reset()
{
    CB3CollidingBody::Reset();
    for (int i = 0; i < m_numWheels; i++) {
        int *restHeight = (int *)&((CVehicle *)this)->m_wheels[i].m_restHeight;
        if (i < 2)
            *restHeight = m_attachHeightFront;
        else
            *restHeight = m_attachHeightRear;
    }
    SCarPartFx *fx = &m_damage->fx;
    fx->Reset(m_def, m_damage);
    CCarHull *hull = OwnHull();
    CopyCarHull(hull, (CCarHull *)m_def->model->hull);
    CInertiaView *b = ((CVehicle *)this)->m_partBodies;
    for (int i = 0; i < m_def->model->numParts; b++, i++) {
        b->m_lastVelocity.v = _mm_setzero_ps();
        b->m_torque.v = _mm_setzero_ps();
        b->m_angImpulse.v = _mm_setzero_ps();
        b->m_angMomentum.v = _mm_setzero_ps();
        b->m_angVelocity.v = _mm_setzero_ps();
    }
    hull->m_hdr.arr[1] = hull->m_b;
    hull->m_hdr.arr[0] = hull->m_a;
    hull->m_hdr.arr[2] = hull->m_c;
    hull->m_hdr.arr[3] = hull->m_d;
    hull->m_hdr.arr[4] = hull->m_e;
    m_crashStartHeight = 9999.0f;
}

// FUNCTION: 0x00125cf0
// Whether the car's body (or, with `withWheels`, one of its wheels that is still on) touches a surface of type 0 to 0x20. In spite of
// the name these are not only the kinds of ground but the walls too (g_surfaceNames, vehicle/entitytable.cpp); a crash ramp (0x26)
// is left out. IsTouchingLevelSurface below looks at the slope.
bool CCarView::IsTouchingHorizontalSurface(bool withWheels)
{
    char bodySurface;
    {
        int i;
        {
            if (m_touching) {
                bodySurface = m_contactSurface;
                int type = 0xFF & (unsigned) bodySurface;
                if (type >= 0) {
                    if (type <= 0x20)
                        return true;
                }
            }
            if (withWheels) {
                i = m_numWheels;
                if (i) {
                    int type;
                    do {
                        i--;
                        if (m_wheels[i].m_onGround) {
                            if (m_damage->wheelState[i] != PART_FLYING) {
                                char wheelSurface = m_wheels[i].m_surface;
                                unsigned long wide = wheelSurface;
                                type = wide & 0xFF;
                                if (type >= 0) {
                                    if (type >= 0 && type <= 0x20)
                                        return true;
                                }
                            }
                        }
                    } while (i != 0);
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x00125d70
// Whether the car's body (or, with `withWheels`, one of its wheels that is still on) touches a surface tilted by less than
// `limit` degrees.
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool withWheels, float limit)
{
    if (car->m_touching && car->m_contactKind) {
        if (AngleBetween(&car->m_contactNormal, &g_vecUp) < limit)
            return true;
    }
    if (!withWheels)
        return false;
    int i = car->m_numWheels;
    if (i != 0) {
        do {
            i--;
            if (car->m_wheels[i].m_onGround && car->m_damage->wheelState[i] != PART_FLYING) {
                if (AngleBetween(&((CVehicle *)car)->m_wheels[i].m_contactNormal, &g_vecUp) < limit)
                    return true;
            }
        } while (i != 0);
    }
    return false;
}

// FUNCTION: 0x00125e20
// One step for the wheels of a wrecked car (from CVehicle::CrashStep 0x123000). Every wheel on the ground that is still
// firmly on (PART_ATTACHED) turns at the speed of the ground under it, and a friction force from a slip curve is applied
// twice: sideways at the wheel's contact point, and forwards at the car's origin (both 0.1 higher, along the car's up
// row). The front wheels (i < 2) use the car's matrix turned by the steering angle and fixed constants; the rear
// wheels the plain matrix and constants that grow with the speed from 20 to 40 m/s. It is the tyre model of ApplyDrivingForces
// (vehicle/playercarphysics.cpp) with nearly the same numbers.
// The statement order, the reused locals, and the wheel read from the car at each use must stay.
void UpdateCrashSteering(CVehicle *car)
{
    CVehicle *c = car;
    CVec4 axis;
    axis.x = 0.0f; axis.y = 1.0f; axis.z = 0.0f;
    float cone = 0.4f;
    float coneNeg = -0.4f;
    float speed = c->m_speed;
    CMatrix steered;                    // the car's matrix turned by the steering
    steered = *c->m_matrix;
    CMatrix turn;
    turn = CMatrix::Rotation(axis, c->m_steerAngle);
    steered = turn * steered;
    for (int i = 0; i < c->m_numWheels; i++) {
        if (!c->m_wheels[i].m_onGround)
            continue;
        if (c->m_damage->wheelState[i])
            continue;
        c->m_wheels[i].m_spinRate = speed / c->m_wheels[i].m_radius;
        c->m_wheels[i].m_spinRate = MinF(c->m_wheels[i].m_spinRate, 999.0f);
        float load = c->m_mass * 5.0f;                      // a quarter of the car's weight (gravity is 20)
        // How fast the car moves at the wheel, along the wheel and across it.
        CVec4 contact;
        contact = c->m_wheelMounts[i]->row[3];
        contact.y = c->m_wheels[i].m_restHeight;
        contact = TransformPoint(*c->m_matrix, contact);
        CVec4 velocity;
        velocity.v = ((CPlayerCar *)c)->VelocityAt(&contact).v;
        CVec4 left, fwd;
        if (i < 2) {
            fwd = steered.row[2];
            left = steered.row[0];
        } else {
            CMatrix *bm = c->m_matrix;
            fwd = bm->row[2];
            left = bm->row[0];
        }
        float sideSpeed;
        DotTo(sideSpeed, left, velocity);
        const float &forwardSpeed = fwd.Dot(velocity);
        float roll = car->m_wheels[i].m_spinRate * c->m_wheels[i].m_radius;     // must be `car` here
        c->m_wheels[i].m_spinRate = forwardSpeed / c->m_wheels[i].m_radius;
        c->m_wheels[i].m_spinRate = MinF(c->m_wheels[i].m_spinRate, 999.0f);
        float slip = forwardSpeed - roll;
        float side = *(MATCH_VOLATILE float *)&sideSpeed;   // MATCH_VOLATILE: must be read once, here
        float len = Sqrt(side * side + slip * slip);
        if (roll == 0.0f)
            roll = 1e-6f;
        if (len == 0.0f)
            len = 1e-7f;
        // How much friction that slip gives, `mag`: the grip, which rises with the slip along a sine curve from none to its full
        // value (curveShare), plus an elastic part (edge), which grows and then dies away. slipForce: how large the slip force must
        // be, against the load, for the end of the curve.
        float slipForce, grip, stiffness;
        if (i < 2) {
            slipForce = 60.0f;
            grip = 2.3f;
            stiffness = 150000.0f;
        } else {
            slipForce = 12.0f;
            float x = speed * 0.025f;
            if (krMinSpeedShare > x)
                x = krMinSpeedShare;
            else if (x > 1.0f)
                x = 1.0f;
            stiffness = x * 500000.0f;
            grip = x * 6.0f;
        }
        float inv = 1.0f / (g_frameTime * 60.0f);           // less in the longer frames below 60 a second
        float stiff = inv * stiffness;
        float t1 = car ? stiff : stiff;                     // ONLY-MATCHING: both arms are the same
        float t2 = inv * grip;
        float ratio = fabsf(t1 * len / (slipForce * roll * load));
        float frac = 1.0f;
        if (!(ratio > 1.0f))
            frac = ratio;
        float ang = 0.4f - frac * 0.8f;                     // from 0.4 without slip to -0.4
        float sinCone = Sin(cone);
        float sinAng = Sin(ang);
        float cosNeg = Cos(coneNeg);
        float sinCone2 = Sin(cone);
        float sinNeg = Sin(coneNeg);
        float cosNeg2 = Cos(coneNeg);
        float curve = (ang - cone) * cosNeg + (sinCone - sinAng);
        float denom = (sinCone2 - sinNeg) - cosNeg2 * 0.8f;
        float curveShare = curve / denom;                   // 0 at 0.4, 1 at -0.4
        float edge = 0.0f;                                  // must be set in front of `mag`
        float mag = (car ? curveShare * t2 : curveShare * t2) * load;      // ONLY-MATCHING: both arms are the same
        edge = ((ang - -0.4f) / roll) * t1 * len * krHalfEdge;
        if (car)                                            // ONLY-MATCHING: both arms are the same
            mag += edge;
        else
            mag += edge;
        // The two forces, against the slip.
        float gain = (-1.0f / len) * mag;
        CVec4 imp = left * (gain * sideSpeed);
        CCarEntity *e = (CCarEntity *)c;
        CVec4 up = c->m_matrix->row[1] * g_crashWheelLever;
        CVec4 at = Vec4Add(up, contact);
        e->ApplyForce(imp, at);
        imp = fwd * (gain * slip);
        CMatrix *bm = c->m_matrix;
        up = bm->row[1] * g_crashWheelLever;
        CVec4 pivot = bm->row[3];
        at = Vec4Add(pivot, up);
        e->ApplyForce(imp, at);
    }
}

// FUNCTION: 0x00126520 ?UpdateHingedPart@@
// One step of a broken (PART_DETACHED) part hanging on its hinge: torques at the middle of the part's box from gravity
// (0,-20,0) * mass, from the change of that point's velocity (* -40 mass) and a quadratic drag (-3 |v| v), all in car space;
// the torque off the hinge axis (EHingeAxis) is dropped; momentum kept at 98%; PartIntegrate. Then the angle is limited to between
// 0 (shut) and m_hingeAngle, which can be negative: past that the part is turned back, its momentum turned round (* -0.7) and, for
// the local player's car, a bang played. The hinge's place is kept and the matrix rebuilt about the axis row from before the step.
// The bang is played at the part's place in the car's space, not in the world: probably a mistake of the original.
void __stdcall UpdateHingedPart(CVehicle *car, int part, float dt)
{
    static const float kPartBangVolume = 100.0f;    // 0x003A2928; must be declared in the function
    CVehicle *vehicle = car;
    CInertiaView *body = &vehicle->m_partBodies[part];
    SCarPartModel *model = vehicle->m_def->model;
    int kind = model->partKind[part];
    const CVec4 &boxMax = model->partBox[part][0];
    const CVec4 &boxMin = model->partBox[part][1];
    CVec4 mid = Vec4Add(boxMax, boxMin) * krHalfPoint;
    CVec4 centre;                   // the middle of the part, in the car's space
    centre.v = TransformPoint(*body->Matrix(), mid).v;
    // The force, the velocity and the middle in the world must each be one variable that is turned or reused in place, and the
    // part's fields must be read through `body` every time.
    CVec4 weight = g_gravity4 * body->m_mass;
    weight.v = TransformDirection(vehicle->m_invMatrix, weight).v;
    body->m_torque = Vec4Add(body->m_torque, Vec4Cross(Vec4Sub(centre, body->Matrix()->row[3]), weight));
    CVec4 worldCentre;
    worldCentre.v = TransformPoint(*vehicle->m_matrix, centre).v;
    CVec4 vel;
    vel.v = ((CPlayerCar *)car)->VelocityAt(&worldCentre).v;
    vel.v = TransformDirection(vehicle->m_invMatrix, vel).v;
    CVec4 &lastVel = body->m_lastVelocity;
    CVec4 force;                        // the previous velocity, then the force
    force.v = lastVel.v;
    lastVel.v = vel.v;
    force = Vec4Sub(vel, force);
    force = force * -(g_crashPartVelDamp * body->m_mass);
    body->m_torque = Vec4Add(body->m_torque, Vec4Cross(Vec4Sub(centre, body->Matrix()->row[3]), force));
    float len = 0.0f - vel.Length();
    force = vel * len * g_crashPartDrag;
    body->m_torque = Vec4Add(body->m_torque, Vec4Cross(Vec4Sub(centre, body->Matrix()->row[3]), force));
    {   // `axis` must be in a block of its own.
    CVec4 axis;                     // the hinge's axis row, from before the step
    if (kind == HINGE_X) {
        body->m_torque.y = 0.0f;
        body->m_torque.z = 0.0f;
        axis.v = body->Matrix()->row[0].v;
    } else if (kind == HINGE_Y) {
        body->m_torque.x = 0.0f;
        body->m_torque.z = 0.0f;
        axis.v = body->Matrix()->row[1].v;
    } else {
        body->m_torque.x = 0.0f;
        body->m_torque.y = 0.0f;
        axis.v = body->Matrix()->row[2].v;
    }
    CVec4 &mom = body->m_angMomentum;
    mom *= g_crashPartSpinKeep;
    PartIntegrate((char *)body, dt);
    float lo = 0.0f;
    float hi = body->m_hingeAngle;
    if (lo > hi) {
        float x = lo;
        lo = hi;
        hi = x;
    }
    CVec4 keep;
    keep.v = body->Matrix()->row[3].v;
    bool clamped = false;
    // Measures the hinge angle and turns the part back to the limit it passed; must be written out for each kind.
    CVec4 flatRow;
    CMatrix turn;
    if (kind == HINGE_X) {
        flatRow.v = body->Matrix()->row[2].v;
        flatRow.x = 0.0f;
        if (!(LengthSq(flatRow) < kVec4ZeroLenSq)) {
            float angle = SignedAngleAbout(&flatRow, &kPartAxisZ, &kPartAxisX);
            if (angle > 180.0f)
                angle -= 360.0f;
            if (angle > hi) {
                turn = CMatrix::Rotation(kPartAxisX, angle - hi);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            } else if (lo > angle) {
                turn = CMatrix::Rotation(kPartAxisX, angle - lo);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            }
        }
    } else if (kind == HINGE_Y) {
        flatRow.v = body->Matrix()->row[2].v;
        flatRow.y = 0.0f;
        if (!IsNearZero(flatRow)) {
            float angle = SignedAngleAbout(&flatRow, &kPartAxisZ, &kPartAxisY);
            if (angle > 180.0f)
                angle -= 360.0f;
            if (angle > hi) {
                turn = CMatrix::Rotation(kPartAxisY, angle - hi);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            } else if (lo > angle) {
                turn = CMatrix::Rotation(kPartAxisY, angle - lo);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            }
        }
    } else {
        flatRow.v = body->Matrix()->row[0].v;
        flatRow.y = 0.0f;
        if (!IsNearZero(flatRow)) {
            float angle = SignedAngleAbout(&body->Matrix()->row[0], &flatRow, &body->Matrix()->row[2]);
            if (angle > 180.0f)
                angle -= 360.0f;
            if (angle > hi) {
                turn = CMatrix::Rotation(body->Matrix()->row[2], angle - hi);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            } else if (lo > angle) {
                turn = CMatrix::Rotation(body->Matrix()->row[2], angle - lo);
                *body->Matrix() = *body->Matrix() * turn;
                clamped = true;
            }
        }
    }
    body->Matrix()->row[3] = keep;
    if (kind == HINGE_X) {
        CMatrix basis = MakeBasisCall(axis, body->Matrix()->row[1]);
        basis.row[3] = body->Matrix()->row[3];
        CMatrix basisCopy = basis;            // must be copied twice, here and below
        *body->Matrix() = basisCopy;
    } else if (kind == HINGE_Y) {
        CMatrix *pm = body->Matrix();
        CMatrix *dst = body->Matrix();    // must be read again, not taken from pm
        *dst = MakeMatrix(axis, pm->row[3], pm->row[2]);
    } else {
        CMatrix basis = LookBasisCall(axis, body->Matrix()->row[1]);
        basis.row[3] = body->Matrix()->row[3];
        CMatrix basisCopy = basis;
        *body->Matrix() = basisCopy;
    }
    if (clamped) {
        mom *= 0.0f - g_crashPartBounce;
        if (vehicle->m_driverKind == DRIVERKIND_LOCAL)
            PartBangSound(&body->Matrix()->row[3], kPartBangVolume);
    }
    }
}
