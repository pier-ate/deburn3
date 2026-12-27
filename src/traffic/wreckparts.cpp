// What happens to a wrecked car: the kick of a crash, breaking off its parts and wheels, the friction of its wheels, and
// the swing of a broken part on its hinge.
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
const float krHalfTurnShare = 0.5f;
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
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/carbody.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "core/matrix.h"                    // TransformPointsInline
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up);

// A cross product as a macro: 0x125790 is compiled with inline_depth(0), so that CVec4::Normalise (0x11640) stays a
// call there, and an inline function would become a call too.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src);
void __stdcall PartIntegrate(char *rec, float dt);

// Six collision planes (three vertices and a unit normal each) that 0x125490 and 0x125790 write into a car.
struct SEnvPlane { CVec4 a, b, c, n; };         // 0x40
struct SEnvPlanes
{
    char      pad[0x11D0];
    SEnvPlane pl[6];                            // +0x11D0
    bool      m_1350;
    bool      m_1351;
};

extern const float g_k3B1A20[];         // 0x003B1A20  0.707f

// One collision plane of 0x125790: n = unit((p - q) x (p - r)).
#define ENV_TRI(dst, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         CVec4 tn;         tn.v = cr;         tn.Normalise();         (dst).a.v = pp;         (dst).b.v = (Q).v;         (dst).c.v = (R).v;         (dst).n.v = tn.v;     }

#define ENV_NORM(n, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         (n).v = cr;         (n).Normalise();     }

// DetachPart must call AddBodyPart through this wrapper, or BindMgrObj (0x1069C0) changes. 0x123000 has one of its own
// (CrashFindWheel in playercarrumble.cpp).
static __forceinline CCarView *DetachFindPart(CCarView *car, int part)
{
    return AddBodyPart(&g_carMgr, car, part, 1);
}

// The sound of the part coming off. DetachPart must call it through this wrapper, or 0x14FE60 changes.
static __forceinline void DetachSound(int part, CCarView *other)
{
    g_trackAudio.PlayPartRemove(part, &other->m_matrix->row[3], 100.0f);
}

static inline int &FlowCounter(CB3CrashAnalyser &r) { return *(int *)((char *)&r + 0x1038); }
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }
#include "vehicle/carentity.h"
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 world clock
#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// The wheels as 0x125E20 sees them: two arrays of the car. It must write m_wheels[i] and m_wheelMatrix[i] at every use.
struct SCrashWheel                      // 0xC0 bytes
{
    float         m_radius;             // +0x00
    char          pad04[8];
    float         m_spin;               // +0x0C (at most 999)
    char          pad10[0x24 - 0x10];
    float         m_contactY;           // +0x24
    char          pad28[0x63 - 0x28];
    unsigned char m_onGround;           // +0x63
    char          pad64[0xC0 - 0x64];
};
struct SCrashWheels
{
    char         pad000[0x870];
    SCrashWheel  m_wheels[4];           // +0x870
    char         padB70[0xCC8 - 0xB70];
    CMatrix     *m_wheelMatrix[4];      // +0xCC8
};
// A dot product stored straight into the caller's variable.
static __forceinline void DotTo(float &out, const CVec4 &a, const CVec4 &b)
{
    __m128 p = _mm_mul_ps(a.v, b.v);
    __m128 y = _mm_shuffle_ps(p, p, 0x39);
    __m128 z = _mm_shuffle_ps(y, y, 0x39);
    _mm_store_ss(&out, _mm_add_ss(_mm_add_ss(p, y), z));
}
#include "cg1/intersection.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
#include "cg1/intersection.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
#include <math.h>
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp)
// Tuning values of the broken parts, beside g_crashWheelLever (0x3EBF84); read by CollideHingedPartWithWorld and UpdateHingedPart. Not
// const in the original.
extern float g_crashPartBounce;         // 0x003EBF6C (.data, 0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (.data, 3.0)
extern float g_crashPartVelDamp;        // 0x003EBF74 (.data, 40.0)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (.data, 0.98)

// 0x000FF270 is CMatrix::Orthonormalise (core/matrix.h; src/net/networkplayer.cpp).
extern CVec4F g_gravity4;               // 0x0040A8A0 (0, -20, 0, 0) (networkcarphysics.cpp)

// UpdateHingedPart must play the sound through this wrapper, or 0x14FC80 changes.
static __forceinline void PartBangSound(const CVec4 *pos, float volume)
{
    g_trackAudio.PlayLargePartRemove(pos, volume);
}
#include "core/vec4init.h"
extern float g_crashPartBounce;
extern float g_crashPartDrag;
extern float g_crashPartVelDamp;
extern float g_crashPartSpinKeep;
extern float g_crashWheelLever;

// FUNCTION: 0x00125100 ?FireAirRamWithDirection@CSlotCar@@
// The crash kick of a car: an impulse dir * 10 * mass (+0x1F0) * scale at a body point picked by the flags
// (8/4: the side box extents +0x1D0/+0x1E0 along -right; 0x21/0x42: front/back +0x1D8/+0x1E8 along fwd, scale
// x1.2; upside down: +0x1D4 * 0.8 along up). Flags 0x90 add the impulse to the force +0x110, otherwise only its
// torque is applied (ApplyForce, then +0x110 restored). Sets the damage block's kick state (+0xCC4 -> +0xFF0,
// +0xFFC time, +0x1015 |= 6 for flags without 0xE0) and plays the crash sound.
void CSlotCar::FireAirRamWithDirection(int flags, float scale, void *dirp)
{
    // Tuning values; must not be const, and must stand in front of the scale they multiply.
    static float g_crashKickScale = 10.0f;      // 0x0041A504
    static float g_crashKickLong = 1.2f;        // 0x0041A500
    char *c = (char *)this;
    const CVec4 *m = CarField<CVec4 *>(c, 0x204);
    const CVec4 &dir = *(const CVec4 *)dirp;
    CVec4 pt;
    CVec4 kick;                         // the damage block's kick state (x, y, z = 0)
    pt.v = m[3].v;
    if (flags & 8)
        pt = Vec4Add(pt, m[0] * (0.0f - CarField<float>(c, 0x1D0)));
    else if (flags & 4)
        pt = Vec4Add(pt, m[0] * (0.0f - CarField<float>(c, 0x1E0)));
    if (!(flags & 0x21)) {
        if (flags & 0x42) {
            pt = Vec4Add(pt, m[2] * CarField<float>(c, 0x1E8));
            scale = g_crashKickLong * scale;
        }
    } else {
        pt = Vec4Add(pt, m[2] * CarField<float>(c, 0x1D8));
        scale = g_crashKickLong * scale;
    }
    if (0.0f > m[1].y)
        pt = Vec4Add(pt, m[1] * CarField<float>(c, 0x1D4) * 0.8f);
    CVec4 iv = dir * g_crashKickScale * CarField<float>(c, 0x1F0) * scale;
    CVec4 imp;                          // must be a copy for ApplyForce; the force add uses iv
    imp.v = iv.v;
    if (!(flags & 0xE0)) {
        kick.x = 0.0f;
        kick.y = 1.0f;
        CarField<char *>(c, 0xCC4)[0x1015] |= 6;
    } else {
        kick.x = 1.0f;
        kick.y = 0.0f;
    }
    kick.z = 0.0f;
    if (!(flags & 0x90)) {
        CVec4 saved;
        saved.v = CarField<CVec4>(c, 0x110).v;
        ((CCarEntity *)c)->ApplyForce(imp, pt);
        CarField<CVec4>(c, 0x110).v = saved.v;
    } else {
        CCarEntity *e = (CCarEntity *)c;
        e->m_force = Vec4Add(e->m_force, iv);
    }
    float *out = (float *)(CarField<char *>(c, 0xCC4) + 0xFF0);
    out[0] = kick.x;
    out[1] = kick.y;
    out[2] = kick.z;
    CarField<float>(CarField<char *>(c, 0xCC4), 0xFFC) = g_worldTime;
    bool state1 = CarField<unsigned char>(c, 0x215) == 1;
    CarField<char>(c, 0x20E) = 0;
    g_trackAudio.PlayAirRam((const CVec3f *)&pt, scale, state1);
}

// FUNCTION: 0x00125380
// The crash kick along one of the car's own axes: right (flags 0x60), forward (0x80) or up.
void CCarView::FireAirRam(int flags, float b, int unused)
{
    CONV_STACK(unused);
    char *p = (char *)m_matrix;
    if ((flags & 0x60) == 0) {
        if (flags & 0x80)
            p += 0x20;
        else
            p += 0x10;
    }
    ((CSlotCar *)this)->FireAirRamWithDirection(flags, b, p);
}

// FUNCTION: 0x001253c0
// Breaks all the parts of the types 0 to 6 and all the wheels. With arg they go to state 2 (broken, still hanging) at
// once; without, the parts only get full wear.
void CCarView::DetachAll(bool arg)
{
    for (int id = 0; id < 7; id++) {
        CPartLayout *layout = m_def->m_layout;
        int idx = -1;
        for (int i = 0; i < layout->m_numParts; i++) {
            if (id == layout->m_partType[i]) {
                idx = i;
                break;
            }
        }
        if (idx >= 0) {
            if (arg) {
                unsigned char *st = &m_damage->m_wheelState[idx + 6];
                if (*st == 0 || *st == 1)
                    *st = 2;
            } else {
                m_damage->m_wheelWear[idx + 6] = krPartBroken;
            }
        }
    }
    for (int i = 0; i < m_numWheels; i++) {
        unsigned char *st = &m_damage->m_wheelState[i];
        if (*st == 0 || *st == 1)
            *st = 2;
        if (!arg)
            m_damage->m_wheelWear[i] = 2.0f;
    }
}

// FUNCTION: 0x00125490
// Gives the car collision planes of its own: a half ring of four triangles around point p, facing n, with the
// half sizes q; Func_125790 is the box form. Each corner must be worked out in its own block with its own copies of the
// factors, the corners must be one array, and 0.707 must be read as g_k3B1A20[0] each time.
void CCarView::ApplyRamp(const CVec4 *q, CVec4 *p, const CVec4 *n)
{
    CONV_STACK(p); CONV_STACK(n);
    SEnvPlanes *box = (SEnvPlanes *)this;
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
        float kx = g_k3B1A20[0], kz = g_k3B1A20[0];
        corner[2].v = _mm_add_ps(_mm_sub_ps(p->v, _mm_mul_ps(_mm_mul_ps(s.v, _mm_load1_ps(&x)), _mm_load1_ps(&kx))),
                                 _mm_mul_ps(_mm_mul_ps(n->v, _mm_load1_ps(&z)), _mm_load1_ps(&kz)));
    }
    {
        float z = q->z;
        corner[3].v = _mm_add_ps(p->v, _mm_mul_ps(n->v, _mm_load1_ps(&z)));
    }
    {
        float z = q->z, x = q->x;
        float kz = g_k3B1A20[0], kx = g_k3B1A20[0];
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
        SEnvPlane &pl = box->pl[i];
        pl.n = Vec4Cross(Vec4Sub(pl.c, box->pl[0].b), Vec4Sub(pl.a, box->pl[0].b));
        pl.n.Normalise();
    }
    box->m_1350 = true;
}

#pragma inline_depth(0)
// FUNCTION: 0x00125790
// Gives the car six collision planes from the six corner points in ch and the axes in target; `flag` chooses along
// which diagonal the first quad is split.
void __stdcall ApplyCrashRamp(bool flag, CEnvChannel *ch, CSlotCar *car, void *target)
{
    CVec4 *v = (CVec4 *)ch;
    CVec4 *t = (CVec4 *)target;
    SEnvPlanes *box = (SEnvPlanes *)car;
    CVec4 n2, p2;
    if (flag) {
        ENV_TRI(box->pl[0], v[5], v[2], v[4]);
        ENV_NORM(n2, v[5], v[3], v[2]);
        p2.v = v[5].v;
    } else {
        ENV_TRI(box->pl[0], v[4], v[5], v[3]);
        ENV_NORM(n2, v[4], v[3], v[2]);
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
    box->m_1351 = true;
}
#pragma inline_depth()

// FUNCTION: 0x00125a50
// Turns a detached part into an object of its own that flies off, with a sound. If there is no free object, the part
// stays "detached" and is tried again.
void __stdcall DetachPart(CCarEntity *car, int part)
{
    char *state = &CarDamage(car)->m_partState[part];
    if (*state == PART_DETACHED) {
        *state = PART_GONE3;
        CCarView *other = DetachFindPart((CCarView *)car, part);
        if (!other) {
            CarDamage(car)->m_partState[part] = PART_DETACHED;
            return;
        }
        other->StartLoosePart();
        DetachSound(part, other);
    }
}

// FUNCTION: 0x00125ac0
// Throws off all the car's loose pieces (kind 2), once.
void CCarView::ReleasePayload()
{
    if (!m_damage->m_1023 && m_damage->m_1024) {
        m_damage->m_1023 = 1;
        for (int i = 0; i < *m_damage->m_1024; i++) {
            CCarView *c = AddBodyPart(&g_carMgr, this, i, 2);
            if (!c)
                break;
            c->StartLoosePart();
        }
    }
}

// FUNCTION: 0x00125b30
// Marks the car as crashed by racer `value`; if that is a local player whose crash is being recorded, their flow record
// counts the car and is told about it. Remembers the height the crash started at.
void CB3VehiclePhysics::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_atRest = false;
        if (g_flowRecords[0].m_active && value == g_flowRecords[0].m_slot) {
            FlowCounter(g_flowRecords[0])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[0].AddCollidingBody((CFlowCar *)this);
        }
        if (g_flowRecords[1].m_active && m_armValue == g_flowRecords[1].m_slot) {
            FlowCounter(g_flowRecords[1])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[1].AddCollidingBody((CFlowCar *)this);
        }
        m_116B = 0;
        m_116C = m_matrix->row[3].y;
    }
}

// FUNCTION: 0x00125bf0
// Resets the car: the wheel's front and rear settings, the damage, the model state copied from the definition, the
// speeds of the swinging parts. The part loop must step `b` and `i` together.
void CB3VehiclePhysics::Reset()
{
    CB3CollidingBody::Reset();
    for (int i = 0; i < m_numWheels; i++) {
        void **p = (void **)((char *)this + 0x894 + i * 0xC0);
        if (i < 2)
            *p = m_CA0;
        else
            *p = m_CB0;
    }
    CPartEffects *fx = (CPartEffects *)((char *)m_damage + 0x300);
    fx->Reset(m_def, m_damage);
    CTrailState *t = Trail();
    CopyTrailState(t, (CTrailState *)((char *)m_def->m_layout + 0x1060));
    char *b = (char *)this;
    for (int i = 0; i < m_def->m_layout->m_numParts; b += 0xC0, i++) {
        ((CVec4 *)(b + 0xD40))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD50))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD60))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD70))->v = _mm_setzero_ps();
        ((CVec4 *)(b + 0xD80))->v = _mm_setzero_ps();
    }
    t->m_hdr.arr[1] = t->m_b;
    t->m_hdr.arr[0] = t->m_a;
    t->m_hdr.arr[2] = t->m_c;
    t->m_hdr.arr[3] = t->m_d;
    t->m_hdr.arr[4] = t->m_e;
    m_116C = 9999.0f;
}

// FUNCTION: 0x00125cf0
// Whether the car's body (or, with `flag`, one of its wheels that is still on) touches a surface of type 0 to 0x20.
bool CCarView::IsTouchingHorizontalSurface(bool flag)
{
    char tmp2;
    {
        int i;
        {
            if (m_touching) {
                tmp2 = m_contactSurface;
                int v = 0xFF & (unsigned) tmp2;
                if (v >= 0) {
                    if (v <= 0x20)
                        return true;
                }
            }
            if (flag) {
                i = m_numWheels;
                if (i) {
                    int w;
                    do {
                        i--;
                        if (m_wheels[i].m_63) {
                            if (m_damage->m_wheelState[i] != 3) {
                                char tmp9 = m_wheels[i].m_60;
                                unsigned long tmp8 = tmp9;
                                w = tmp8 & 0xFF;
                                if (w >= 0) {
                                    if (w >= 0 && w <= 0x20)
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
// Whether the car's body (or, with `flag`, one of its wheels that is still on) touches a surface tilted by less than
// `limit`.
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool flag, float limit)
{
    if (car->m_touching && car->m_contactKind) {
        if (AngleBetween(&car->m_contactNormal, &g_vecUp) < limit)
            return true;
    }
    if (!flag)
        return false;
    int i = car->m_numWheels;
    if (i != 0) {
        do {
            i--;
            if (car->m_wheels[i].m_63 && car->m_damage->m_wheelState[i] != 3) {
                // the vector at wheel + 0x840 sits just before the wheel record's +0x30 block
                if (AngleBetween((const CVec4 *)((char *)car + 0x840 + i * 0xC0), &g_vecUp) < limit)
                    return true;
            }
        } while (i != 0);
    }
    return false;
}

// FUNCTION: 0x00125e20
// One step for the wheels of a wrecked car (from CVehicle::CrashStep 0x123000). Every wheel on the ground that is not
// damaged (damage +0x4AC) turns at the speed of the ground under it, and a friction force from a slip curve is applied
// twice: sideways at the wheel's contact point, and forwards at the car's origin (both 0.1 higher, along the car's up
// row). The front wheels (i < 2) use the car's matrix turned by the steering (+0x1164) and stiff constants; the rear
// wheels the plain matrix and constants scaled by the speed.
// The statement order, the reused locals, and the wheel read from the car at each use must stay.
void UpdateCrashSteering(CVehicle *car)
{
    char *c = (char *)car;
    SCrashWheels *cw = (SCrashWheels *)car;
    CVec4 axis;
    axis.x = 0.0f; axis.y = 1.0f; axis.z = 0.0f;
    float cone = 0.4f;
    float coneNeg = -0.4f;
    float speed = CarField<float>(c, 0xBC);
    CMatrix A;
    A = *CarField<CMatrix *>(c, 0x204);
    CMatrix B;
    B = CMatrix::Rotation(axis, CarField<float>(c, 0x1164));
    A = B * A;
    for (int i = 0; i < CarField<signed char>(c, 0x1169); i++) {
        if (!cw->m_wheels[i].m_onGround)
            continue;
        if (CarField<unsigned char>(CarField<char *>(c, 0xCC4), 0x4AC + i))
            continue;
        cw->m_wheels[i].m_spin = speed / cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = MinF(cw->m_wheels[i].m_spin, 999.0f);
        float k5 = CarField<float>(c, 0x1F0) * 5.0f;
        CVec4 P;
        P = cw->m_wheelMatrix[i]->row[3];
        P.y = cw->m_wheels[i].m_contactY;
        P = TransformPoint(*CarField<CMatrix *>(c, 0x204), P);
        CVec4 V;
        V.v = ((CPlayerCar *)c)->VelocityAt(&P).v;
        CVec4 right, fwd;
        if (i < 2) {
            fwd = A.row[2];
            right = A.row[0];
        } else {
            CMatrix *bm = CarField<CMatrix *>(c, 0x204);
            fwd = bm->row[2];
            right = bm->row[0];
        }
        float vR;
        DotTo(vR, right, V);
        const float &vF = fwd.Dot(V);
        float roll = cw->m_wheels[i].m_spin * cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = vF / cw->m_wheels[i].m_radius;
        cw->m_wheels[i].m_spin = MinF(cw->m_wheels[i].m_spin, 999.0f);
        float slip = vF - roll;
        float vr = *(MATCH_VOLATILE float *)&vR;            // MATCH_VOLATILE: must be read once, here
        float len = Sqrt(vr * vr + slip * slip);
        if (roll == 0.0f)
            roll = 1e-6f;
        if (len == 0.0f)
            len = 1e-7f;
        float steep, c2, c3;
        if (i < 2) {
            steep = 60.0f;
            c2 = 2.3f;
            c3 = 150000.0f;
        } else {
            steep = 12.0f;
            float x = speed * 0.025f;
            if (krHalfTurnShare > x)
                x = krHalfTurnShare;
            else if (x > 1.0f)
                x = 1.0f;
            c3 = x * 500000.0f;
            c2 = x * 6.0f;
        }
        float inv = 1.0f / (g_frameTime * 60.0f);
        float stiff = inv * c3;
        float t1 = car ? stiff : stiff;                     // ONLY-MATCHING: both arms are the same
        float t2 = inv * c2;
        float ratio = fabsf(t1 * len / (steep * roll * k5));
        float frac = 1.0f;
        if (!(ratio > 1.0f))
            frac = ratio;
        float ang = 0.4f - frac * 0.8f;
        float sinCone = Sin(cone);
        float sinAng = Sin(ang);
        float cosNeg = Cos(coneNeg);
        float sinCone2 = Sin(cone);
        float sinNeg = Sin(coneNeg);
        float cosNeg2 = Cos(coneNeg);
        float curve = (ang - cone) * cosNeg + (sinCone - sinAng);
        float denom = (sinCone2 - sinNeg) - cosNeg2 * 0.8f;
        float mc = curve / denom;
        float edge = 0.0f;                                  // must be set in front of `mag`
        float mag = (car ? mc * t2 : mc * t2) * k5;         // ONLY-MATCHING: both arms are the same
        edge = ((ang - -0.4f) / roll) * t1 * len * krHalfEdge;
        if (car)                                            // ONLY-MATCHING: both arms are the same
            mag += edge;
        else
            mag += edge;
        float G = (-1.0f / len) * mag;
        CVec4 imp = right * (G * vR);
        CCarEntity *e = (CCarEntity *)c;
        CVec4 up = CarField<CMatrix *>(c, 0x204)->row[1] * g_crashWheelLever;
        CVec4 at = Vec4Add(up, P);
        e->ApplyImpulse(imp, at);
        imp = fwd * (G * slip);
        CMatrix *bm = CarField<CMatrix *>(c, 0x204);
        up = bm->row[1] * g_crashWheelLever;
        CVec4 pivot = bm->row[3];
        at = Vec4Add(pivot, up);
        e->ApplyImpulse(imp, at);
    }
}

// FUNCTION: 0x00126520 ?UpdateHingedPart@@
// One step of a broken (state 2) part hanging on its hinge: torques at the hinge mid point (model +0xEA0/+0xEB0
// part boxes) from gravity (0,-20,0) * mass, from the change of the point's velocity (* -40 mass) and a quadratic
// drag (-3 |v| v), all in car space; the torque off the hinge axis (kind model +0xADC: 0 = x, 1 = y, else z) is
// dropped; momentum kept at 98%; PartIntegrate; then the hinge angle is limited to [min(0, +0xB0), max(0, +0xB0)]
// (a turn back past the limit, momentum * -0.7 and a bang sound for the player's car), the hinge position kept
// and the basis rebuilt about the axis row from before the step.
void __stdcall UpdateHingedPart(CVehicle *car, int part, float dt)
{
    static const float kPartBangVolume = 100.0f;    // 0x003A2928; must be declared in the function
    char *c = (char *)car;
    char *body = c + 0xCE0 + part * 0xC0;
    char *model = CarField<char *>(CarField<char *>(c, 0xCC0), 0x40);
    int kind = (unsigned char)model[0xADC + part];
    const CVec4 &ha = *(const CVec4 *)(model + (part + 0x75) * 0x20);
    const CVec4 &hb = *(const CVec4 *)(model + 0xEB0 + part * 0x20);
    CVec4 mid = Vec4Add(ha, hb) * krHalfPoint;
    CVec4 P;
    P.v = TransformPoint(*CarField<CMatrix *>(body, 0xB8), mid).v;
    // The force, the velocity and the hinge vector must each be one variable that is turned or reused in place, and the
    // part's fields must be read through `body` every time.
    CVec4 g = g_gravity4 * CarField<float>(body, 0xB4);
    g.v = TransformDirection(CarField<CMatrix>(c, 0x70), g).v;
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), g));
    CVec4 hinge;                    // the hinge point in the world
    hinge.v = TransformPoint(*CarField<CMatrix *>(c, 0x204), P).v;
    CVec4 vel;
    vel.v = ((CPlayerCar *)car)->VelocityAt(&hinge).v;
    vel.v = TransformDirection(CarField<CMatrix>(c, 0x70), vel).v;
    CVec4 &pv = CarField<CVec4>(body, 0x60);
    CVec4 f;                        // the previous velocity, then the force
    f.v = pv.v;
    pv.v = vel.v;
    f = Vec4Sub(vel, f);
    f = f * -(g_crashPartVelDamp * CarField<float>(body, 0xB4));
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), f));
    float len = 0.0f - vel.Length();
    f = vel * len * g_crashPartDrag;
    CarField<CVec4>(body, 0x70) = Vec4Add(CarField<CVec4>(body, 0x70), Vec4Cross(Vec4Sub(P, CarField<CMatrix *>(body, 0xB8)->row[3]), f));
    {   // `axis` must be in a block of its own.
    CVec4 axis;                     // the hinge's axis row, from before the step
    if (kind == 0) {
        CarField<CVec4>(body, 0x70).y = 0.0f;
        CarField<CVec4>(body, 0x70).z = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[0].v;
    } else if (kind == 1) {
        CarField<CVec4>(body, 0x70).x = 0.0f;
        CarField<CVec4>(body, 0x70).z = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[1].v;
    } else {
        CarField<CVec4>(body, 0x70).x = 0.0f;
        CarField<CVec4>(body, 0x70).y = 0.0f;
        axis.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
    }
    CVec4 &mom = CarField<CVec4>(body, 0x90);
    mom *= g_crashPartSpinKeep;
    PartIntegrate(body, dt);
    float lo = 0.0f;
    float hi = CarField<float>(body, 0xB0);
    if (lo > hi) {
        float x = lo;
        lo = hi;
        hi = x;
    }
    CVec4 keep;
    keep.v = CarField<CMatrix *>(body, 0xB8)->row[3].v;
    bool clamped = false;
    // Measures the hinge angle and turns the part back to the limit it passed; must be written out for each kind.
    CVec4 v;
    CMatrix R;
    if (kind == 0) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.x = 0.0f;
        if (!(LengthSq(v) < kVec4ZeroLenSq)) {
            float a = SignedAngleAbout(&v, &kPartAxisZ, &kPartAxisX);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(kPartAxisX, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(kPartAxisX, a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    } else if (kind == 1) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.y = 0.0f;
        if (!IsNearZero(v)) {
            float a = SignedAngleAbout(&v, &kPartAxisZ, &kPartAxisY);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(kPartAxisY, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(kPartAxisY, a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    } else {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[0].v;
        v.y = 0.0f;
        if (!IsNearZero(v)) {
            float a = SignedAngleAbout(&CarField<CMatrix *>(body, 0xB8)->row[0], &v, &CarField<CMatrix *>(body, 0xB8)->row[2]);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(CarField<CMatrix *>(body, 0xB8)->row[2], a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(CarField<CMatrix *>(body, 0xB8)->row[2], a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    }
    CarField<CMatrix *>(body, 0xB8)->row[3] = keep;
    if (kind == 0) {
        CMatrix m = MakeBasisCall(axis, CarField<CMatrix *>(body, 0xB8)->row[1]);
        m.row[3] = CarField<CMatrix *>(body, 0xB8)->row[3];
        CMatrix mc = m;            // must be copied twice, here and below
        *CarField<CMatrix *>(body, 0xB8) = mc;
    } else if (kind == 1) {
        CMatrix *pm = CarField<CMatrix *>(body, 0xB8);
        CMatrix *dst = CarField<CMatrix *>(body, 0xB8);    // must be read again, not taken from pm
        *dst = MakeMatrix(axis, pm->row[3], pm->row[2]);
    } else {
        CMatrix m = LookBasisCall(axis, CarField<CMatrix *>(body, 0xB8)->row[1]);
        m.row[3] = CarField<CMatrix *>(body, 0xB8)->row[3];
        CMatrix mc = m;
        *CarField<CMatrix *>(body, 0xB8) = mc;
    }
    if (clamped) {
        mom *= 0.0f - g_crashPartBounce;
        if (CarField<char>(c, 0x215) == 1)
            PartBangSound(&CarField<CMatrix *>(body, 0xB8)->row[3], kPartBangVolume);
    }
    }
}
