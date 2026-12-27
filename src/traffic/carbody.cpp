// The physics body every car has: first set-up, clearing it, binding it to a car model and its damage state, and the
// loose parts of a crashed car (their inertia, their contacts and their swing). Also two matrix helpers.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fadelevel.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>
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

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krTrailerMaxAngle  = 15.0f;
const float krTrailerAngleStep = 8.0f;
const float krTrailerUp        = 1.0f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants377(float r) { return r * krTrailerMaxAngle + r * krTrailerAngleStep; }

// FUNCTION: 0x00121bc0
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up)
{
    CONV_STACK_ASM(fwd);
    CMatrix m = LookAt(fwd, up);
    m.row[3] = pos;
    return m;
}

// The cross product must be a macro here: MakeBasis is compiled with inline_depth(0), so that CVec4::Normalise
// (0x11640) stays a call.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// Every caller must call it through MakeBasisCall (core/basis.h).
// FUNCTION: 0x00121c00
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b)
{
    CMatrix m;
    m.row[0].v = a.v;
    m.row[1].v = b.v;
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    m.row[2].Normalise();
    CROSS(m.row[1].v, m.row[2].v, m.row[0].v);
    return m;
}
#pragma inline_depth()

// FUNCTION: 0x00122090
void CBodyView::AddTorqueAt(const CVec4 &point, const CVec4 &force)
{
    CVec4 r = Vec4Sub(point, m_matrix->row[3]);
    CVec4 t = Vec4Cross(r, force);
    m_torque = Vec4Add(m_torque, t);
}

// FUNCTION: 0x00121eb0
// Sets the body's inverse inertia to the diagonal (a, b, c) and works out its world version. Both products must use the
// one `t` and be read back through the returned pointer.
void CInertiaView::Init(float a, float b, float c)
{
    // The stores must go through these copies of the row pointer.
    CVec4 *c1;
    CVec4 *c0;
    c0 = c1 = m_local.row;
    c0[0].x = a;
    c0[0].y = 0.0f;
    c0[0].z = 0.0f;
    c0[1].x = 0.0f;
    c0[1].z = 0.0f;
    c1[1].y = b;
    CVec4 *row = c1;
    CVec4 *row2 = row;
    row2[2].x = 0.0f;
    row2[2].y = 0.0f;
    CMat3 rt;
    c1[2].z = c;
    CMat3 r;
    rt = r = *m_basis;
    Mat3Transpose(&rt);
    CMat3 t;
    m_world = *Mat3Mul(&t, rt, m_local);
    m_world = *Mat3Mul(&t, m_world, r);
}

// FUNCTION: 0x00121c90
void CWheelRec::Reset()
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    memset(this, 0, sizeof(*this));
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    m_pos = zero;
    m_contactPoint = zero;
    m_contactNormal = up;
    m_lastPos.v = _mm_setzero_ps();
    m_lastContactPoint.v = _mm_setzero_ps();
    m_driveTorque = 0.0f;
    m_spinAngle = 0.0f;
    m_spinRate = 0.0f;
    m_lastRideHeight = 0.0f;
    m_rideHeight = 0.0f;
    m_68 = 0.0f;
    m_skidState = 0;
    m_A0 = 0;
    m_A1 = 0;
    m_A2 = 0;
    m_A4 = 0;
    m_A5 = 0;
    m_A6 = 0;
    m_A7 = 0;
    m_90 = 0;
    m_94 = -krTrailerUp;
    m_surface = 0;
    m_bump = 0;
    m_onGround = 0;
    m_landed = 0;
    m_restHeight = 0.0f;
}

// FUNCTION: 0x00122c20
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src)
{
    dst->m_hdr = src->m_hdr;
    for (int i = 0; i < 40; i++)
        dst->m_a[i] = src->m_a[i];
    for (int i = 0; i < 40; i++)
        dst->m_b[i] = src->m_b[i];
    for (int i = 0; i < 22; i++)
        dst->m_c[i] = src->m_c[i];
    for (int i = 0; i < 60; i++)
        dst->m_d[i] = src->m_d[i];
    for (int i = 0; i < 22; i++)
        dst->m_e[i] = src->m_e[i];
    return dst;
}

// ---- The car physics set-up reached from ResetEntityTable / InitRacerSlot. Fields are reached by their offset. ----
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
struct CRumbleSlot;
bool __stdcall PrepareCollidingBody(CRumbleSlot *s);     // 0x00109270 (src/vehicle/rigidbody.cpp)
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }
#include "vehicle/contactstore.h"       // g_rumbleHead 0x005A3AA0
#include "core/vec4init.h"
extern CVec4F g_vecZero4A3830;          // 0x004A3830 (zero vector)

static inline void Mat3SetIdentity(CMat3 &m)
{
    m.row[0].x = 1.0f; m.row[0].y = 0.0f; m.row[0].z = 0.0f;
    m.row[1].x = 0.0f; m.row[1].y = 1.0f; m.row[1].z = 0.0f;
    m.row[2].x = 0.0f; m.row[2].y = 0.0f; m.row[2].z = 1.0f;
}

// FUNCTION: 0x00121d70
// Resets one part record (0xC0 bytes at car+0xCE0): the world tensor from the identity, the mass 260.
int __stdcall ResetPartRecord(CInertiaView *rec)
{
    CONV_STACK(rec);
    CMat3 a;
    Mat3SetIdentity(a);
    CMat3 b;
    Mat3SetIdentity(b);
    CMat3 at = a;
    CMat3 t;
    Mat3Mul(&t, at, rec->m_local);
    rec->m_world = t;
    CMat3 t2;
    Mat3Mul(&t2, rec->m_world, b);
    rec->m_world = t2;
    char *r = (char *)rec;
    CVec4 *v = (CVec4 *)(r + 0x60);
    v[0].v = _mm_setzero_ps();
    v[1].v = _mm_setzero_ps();
    v[2].v = _mm_setzero_ps();
    v[3].v = _mm_setzero_ps();
    v[4].v = _mm_setzero_ps();
    CarField<float>(r, 0xB0) = 0.0f;
    CarField<float>(r, 0xB4) = 260.0f;
    CarField<int>(r, 0xB8) = 0;
    CarField<int>(r, 0xBC) = 0;
    return 0;
}

// FUNCTION: 0x00121f80
// The part's inverse inertia from its box (min at +0, max at +0x10) and mass (+0xB4).
void SetPartInertia(CInertiaView *rec, const float *box)
{
    float hx = MaxF(box[0], 0.0f - box[4]);
    float hy = MaxF(box[1], 0.0f - box[5]);
    float hz = MaxF(box[2], 0.0f - box[6]);
    float z2 = hz * hz, y2 = hy * hy;
    CVec4 inv;                          // must hold the first two results only; keep the order of the squares
    inv.x = 1.0f / ((y2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float x2 = hx * hx;
    inv.y = 1.0f / ((x2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float c = 1.0f / ((x2 + y2) * CarField<float>(rec, 0xB4) * 0.5f);
    rec->Init(inv.x, inv.y, c);
}

// FUNCTION: 0x001220f0
// The contact impulse of a part body: j = -(1 + e)(n.v) / (1/mass +
// n.((I^-1 (r x n)) x r)), r = point - the part position, I^-1 the world tensor rows +0x30, mass +0xB4;
// out = n * |j|. The part-body twin of ContactImpulse (src/vehicle/rigidbody.cpp).
float __stdcall PartContactImpulse(CInertiaView *part, const CVec4 *n, const CVec4 *point, const CVec4 *v, float e,
                                   CVec4 *out)
{
    __m128 nv = n->v;                   // must be read once, here
    float vn = n->Dot(*v);
    CVec4 r = Vec4Sub(*point, ((const CMatrix *)part->m_basis)->row[3]);
    CVec4 rxn = Vec4Cross(r, *n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(part->m_world.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(part->m_world.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(part->m_world.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / CarField<float>(part, 0xB4) + Vec4Cross(w, r).Dot(*n);
    float num = (e + 1.0f) * vn;
    float j = (0.0f - num) / denom;
    float aj = fabsf(j);                // must be fabsf, not Abs
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&aj));
    return j;
}

// FUNCTION: 0x00122500
// First-time set-up of a car's physics body (at boot, from ResetVehicleBank / ResetNetState): the shared
// rumble head at +0x200, the body reset, six default wheels and the suspension defaults.
// ONLY-MATCHING: the three BLOCK_BORDERs, the three volatile reads and the order of the stores must stay.
void ConstructVehiclePhysics(CVehicle *car)
{
    char *c = (char *)car;
    CarField<char>(c, 0x215) = 0;
    CarField<int>(c, 0x204) = 0;
    CarField<CRumbleHead *>(c, 0x200) = &g_rumbleHead;
    g_rumbleHead.m_count = 0;
    g_rumbleHead.m_triList = g_rumblePoolA;
    g_rumbleHead.m_idList = g_rumblePoolB;
    PrepareCollidingBody((CRumbleSlot *)car);
    // The six wheels at +0x820 (0xC0 each) and their damage slots at +0xCC8. The first and the last wheel must be written
    // out, not done in the loop.
    CarField<float>(c, 0x88C) = 1.0f;
    CarField<float>(c, 0x890) = 1.0f;
    BLOCK_BORDER(wheel0)
    CarField<float>(c, 0x870) = 29.0f;
    CarField<int>(c, 0xCC8) = 0;
    for (int i = 1; i < 5; i++) {
        char *w = c + 0x820 + i * 0xC0;
        CarField<float>(w, 0x6C) = 1.0f;
        CarField<float>(w, 0x70) = 1.0f;
        CarField<float>(w, 0x50) = 29.0f;
        CarField<int>(c, 0xCC8 + i * 4) = 0;
    }
    CarField<float>(c, 0xC4C) = 1.0f;
    CarField<float>(c, 0xC50) = 1.0f;
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(limits)
    // MATCH_VOLATILE: the three limits must be read here and in this order.
    float limitB = *(const MATCH_VOLATILE float *)&g_k3B174C;       // 60000
    float limitC = *(const MATCH_VOLATILE float *)&g_k3A3408;       // 5000
    CarField<float>(c, 0xC30) = 29.0f;
    float limitA = *(const MATCH_VOLATILE float *)&g_k3A69B4;       // 0.2
    CarField<int>(c, 0xCDC) = 0;
    CarField<char>(c, 0x1169) = 0;
    CarField<char>(c, 0x116A) = 0;
    _mm_store_ss(&CarField<float>(c, 0xCA0), zero);
    _mm_store_ss(&CarField<float>(c, 0xCB0), zero);
    _mm_store_ss(&CarField<float>(c, 0x1164), zero);
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0xCAC) = limitA;
    CarField<float>(c, 0xCA8) = limitB;
    CarField<float>(c, 0xCA4) = limitC;
    CarField<float>(c, 0xCBC) = limitA;
    CarField<float>(c, 0xCB8) = limitB;
    CarField<float>(c, 0xCB4) = limitC;
    CarField<char>(c, 0x1352) = 1;
    BLOCK_BORDER(state)
    CarField<char>(c, 0x1160) = 0;
    CarField<char>(c, 0x238) = 0;
    CarField<char>(c, 0x239) = 0;
    CarField<char>(c, 0x23A) = 0;
    CarField<char>(c, 0x20C) = 2;
    CarField<char *>(c, 0x208) = c + 0x220;
    CarField<CVec4>(c, 0x1E0) = g_vecZero4A3830;
    CarField<CVec4>(c, 0x1D0) = g_vecZero4A3830;
    CarField<float>(c, 0x1C0) = g_vecZero4A3830.x;
    CarField<float>(c, 0x1C4) = g_vecZero4A3830.y;
    CarField<float>(c, 0x1C8) = g_vecZero4A3830.z;
    CarField<float>(c, 0x1CC) = 2.0f;
}

// FUNCTION: 0x00122710
// Clears a car's physics state (wheels, parts, contacts) before its set-up. Returns PrepareCollidingBody's
// result (the caller 0x110420 ignores it).
bool PrepareVehiclePhysics(CVehicle *car)
{
    char *c = (char *)car;
    bool ok = PrepareCollidingBody((CRumbleSlot *)car);
    if (ok) {
        memset(c + 0x220, 0, 0x180 * 4);
        memset(c + 0x820, 0, 0x120 * 4);
        memset(c + 0xCA0, 0, 0x20);
        CarField<int>(c, 0xCC0) = 0;
        CarField<int>(c, 0xCC4) = 0;
        memset(c + 0xCC8, 0, 0x18);
        memset(c + 0xCE0, 0, 0x120 * 4);
        CarField<float>(c, 0x1164) = 0.0f;
        CarField<short>(c, 0x1160) = 0;
        CarField<char>(c, 0x1168) = 0;
        CarField<char>(c, 0x1169) = 0;
        CarField<char>(c, 0x116A) = 0;
        CarField<char>(c, 0x116B) = 0;
        CarField<float>(c, 0x116C) = 9999.0f;
        memset(c + 0x1170, 0, 0x40);
        memset(c + 0x11B0, 0, 0x20);
        memset(c + 0x11D0, 0, 0x180);
        CarField<char *>(c, 0x208) = c + 0x220;
        CarField<char>(c, 0x1350) = 0;
        CarField<char>(c, 0x1351) = 0;
        CarField<char>(c, 0x20C) = 2;
        CarField<char>(c, 0x1353) = 0;
        CarField<char>(c, 0x1354) = 0;
    }
    return ok;
}

// BindModel must call SCarPartFx::Prepare through this wrapper, or 0x131780 further down changes.
static __forceinline void BindPartFx(char *dmg, const void *def)
{
    ((SCarPartFx *)(dmg + 0x300))->Prepare((SCarDefinition *)def, (SCarDamage *)dmg);
}

// FUNCTION: 0x00122830 ?BindModel@CVehicle@@
// Binds the car to its definition (def: +0x40 the model data) and damage state: wheels, part records, the
// part effects, the inertia box and the trail state.
bool CVehicle::BindModel(const void *defp, const void *damagep)
{
    char *c = (char *)this;
    char *def = (char *)defp;
    char *dmg = (char *)damagep;
    PrepareCollidingBody((CRumbleSlot *)this);
    CarField<char *>(c, 0xCC4) = dmg;
    CarField<char *>(c, 0xCC0) = def;
    CarField<char *>(c, 0x204) = def;
    char *model = CarField<char *>(def, 0x40);
    CarField<char>(c, 0x1169) = model[0xD];
    int i = 0;
    // Must stay a do-while behind a test, with walked pointers for the health and the wheel and an index for the rest.
    if (i < CarField<char>(c, 0x1169)) {
        int *health = (int *)(dmg + 0x4D0);
        int *wp = (int *)(c + 0x890);           // the wheel record's +0x70
        do {
            char *src = dmg + i * 0x40;
            ((CWheelRec *)(wp - 28))->Reset();
            CarField<char *>(c, 0xCC8 + i * 4) = src;
            wp[0] = CarField<int>(src, 0);
            wp[-1] = CarField<int>(src, 0x14);  // +0x6C
            wp[-8] = *health;                   // +0x50
            i++;
            health++;
            wp += 48;                           // 0xC0
        } while (i < CarField<char>(c, 0x1169));
    }
    for (; i < 6; i++)
        CarField<float>(c, 0x894 + i * 0xC0) = 0.0f;
    BindPartFx(CarField<char *>(c, 0xCC4), CarField<char *>(c, 0xCC0));
    // ONLY-MATCHING: the zero made in front of the block border, and the three stores from it.
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(still)
    CarField<char>(c, 0x20C) = 2;
    _mm_store_ss(&CarField<float>(c, 0x1C0), zero);
    _mm_store_ss(&CarField<float>(c, 0x1C4), zero);
    _mm_store_ss(&CarField<float>(c, 0x1C8), zero);
    CarField<int>(c, 0x1CC) = CarField<int>(CarField<char *>(def, 0x40), 0x14);
    const CVec4 *box = (const CVec4 *)(CarField<char *>(def, 0x40) + 0xE80);
    CarField<CVec4>(c, 0x1D0) = box[0];
    CarField<CVec4>(c, 0x1E0) = box[1];
    char *trail = c + 0x220;
    CopyTrailState((CTrailState *)trail, (const CTrailState *)(CarField<char *>(def, 0x40) + 0x1060));
    CarField<char *>(trail, 4) = trail + 0xA0;
    CarField<char *>(trail, 0) = trail + 0x1C;
    CarField<char *>(trail, 8) = trail + 0x320;
    CarField<char *>(trail, 0xC) = trail + 0x480;
    CarField<char *>(trail, 0x10) = trail + 0x4F8;
    CarField<char *>(c, 0x208) = trail;
    CarField<char>(c, 0x20C) = 2;
    memset(c + 0xCE0, 0, 0x120 * 4);
    for (int k = 0; k < CarField<char>(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40), 0xC); k++) {
        struct SPartRec { char b[0xC0]; };      // the part records at +0xCE0; must be indexed at every use
        ResetPartRecord((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k]);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xB0) = CarField<int>(CarField<char *>(def, 0x40), 0xAFC + k * 4);
        ((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k])->m_basis = (CMat3 *)(dmg + 0x180 + k * 0x40);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xBC) = 0;
        SetPartInertia((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k], (const float *)(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + 0xEA0 + k * 0x20));
    }
    CarField<char>(c, 0x116A) = CarField<char>(c, 0x1169);
    CarField<char *>(c, 0xCC4)[0x1014] = 0;
    float *f1164 = &CarField<float>(c, 0x1164);    // these two must be stored through pointers
    *f1164 = 0.0f;
    char *b1160 = &CarField<char>(c, 0x1160);
    *b1160 = 0;
    // The damage pointer (+0xCC4) must be read again at every use; each group of floats must go through one pointer.
    float *v = (float *)(CarField<char *>(c, 0xCC4) + 0x490);
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0x1F8) = 0.0f;
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    CarField<float>(CarField<char *>(c, 0xCC4), 0x49C) = 9999.0f;
    memset(c + 0x11D0, 0, 0x60 * 4);
    CarField<char>(c, 0x1350) = 0;
    CarField<char>(c, 0x1351) = 0;
    CarField<char *>(c, 0xCC4)[0x1016] = 0;
    CarField<int>(CarField<char *>(c, 0xCC4), 0x1024) = 0;
    CarField<char *>(c, 0xCC4)[0x1023] = 0;
    CarField<char *>(c, 0xCC4)[0x1015] = 0;
    CarField<char *>(c, 0xCC4)[0x1017] = 0;
    CarField<char *>(c, 0xCC4)[0x1019] = 0;
    CarField<char *>(c, 0xCC4)[0x1018] = 0;
    CarField<char *>(c, 0xCC4)[0x101A] = 0;
    float *z = (float *)(CarField<char *>(c, 0xCC4) + 0xFF0);
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    z = (float *)(CarField<char *>(c, 0xCC4) + 0x1000);
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    CarField<char>(c, 0x116B) = 0;
    memset(c + 0x11B0, 0, 0x20);
    CarField<char>(c, 0x1353) = 0;
    CarField<char>(c, 0x1354) = 0;
    return true;
}

#include "vehicle/carentity.h"

#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// ---- The contact of a broken part (parts in state 2 swing and are knocked off). ----
#include "cg1/intersection.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
extern CVec4F g_boxClipMin;           // 0x0040A5E0 .data (1000, 1000, 1000, 0)
extern CVec4F g_boxClipMax;           // 0x0040A5F0 .data (-1000, -1000, -1000, 0)
static inline void MvpSet4(CVec4 &v, const float *f) { v.x = f[0]; v.y = f[1]; v.z = f[2]; v.w = f[3]; }


// ClipTriangleAabb 0x1B0C00 (src/cg1/math/intersection.cpp) as the game expands it in BoxContactTriangles: clips a triangle
// to a box, by its x, z and y slabs. Must be a helper with `tmp` inside.
static __forceinline int ClipTriangleAabbInline(CVec4 *out, const CVec4 *tri, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->b.x, box->a.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->b.z, box->a.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->b.y, box->a.y);
    if (n < 3)
        return 0;
    return n;
}

// FUNCTION: 0x00107950 ?BoxContactTriangles@@
// Box against a gathered triangle list: each triangle is taken into the box's space (inv), clipped to the box
// (ClipTriangleToBox's x/z/y slabs); a kept polygon adds its triangle normal (+0x30) to the normal sum, its
// centroid (in world space through m) to the point sum, and its corners 1..n-1 to the min/max (a/b); surf is the
// last kept triangle's surface. Out: the mean point, the normalised normal sum and the push-out along it, scaled
// by the smallest face distance of the box along the local normal (at least 0.005). Returns the hit flag.
bool BoxContactTriangles(void *boxp, CMatrix *m, void *invp, void *listp, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push)
{
    const CAabb *box = (const CAabb *)boxp;
    const CRumbleHead *list = (const CRumbleHead *)listp;
    int nil;                                       // ONLY-MATCHING: a zero the compiler does not know to be constant
    memset(&nil, 0, sizeof(nil));
    bool hit = false;
    int count = nil;
    CVec4 mn, mx;
    mn = g_boxClipMin;
    mx = g_boxClipMax;
    push->v = _mm_setzero_ps();
    CVec4 sumP, sumN;
    sumP.v = _mm_setzero_ps();
    sumN.v = _mm_setzero_ps();
    CVec4 c;                                       // the centroid, and the box-space point after the loop (must be one variable)
    int i = 0;
    bool ret;
    if (list->m_count <= nil) {
        ret = *(bool *)&nil;
    out:
        return ret;
    }
    if (!hit) do {                          // ONLY-MATCHING: always true here
        // The triangle (list->m_triList + i * 0x40) must be read again at each use; no local for it.
        CVec4 poly[3];
        TransformPointsInline((const CMatrix *)invp, poly, (const CVec4 *)(list->m_triList + i * 0x40), 3);
        CVec4 clip[32];
        int n = ClipTriangleAabbInline(clip, poly, box);
        if (n < 3)
            continue;
        hit = true;
        sumN += ((const CVec4 *)(list->m_triList + i * 0x40))[3];
        c = clip[0];
        for (int k = 1; k < n; k++) {
            c += clip[k];
            mn = Vec4Min(mn, clip[k]);
            mx = Vec4Max(mx, clip[k]);
        }
        c = c * (1.0f / (float)n);
        CVec4 ln = TransformDirection(*(const CMatrix *)invp, ((const CVec4 *)(list->m_triList + i * 0x40))[3]);   // unused in the original too
        (void)ln;
        c = TransformPoint(*m, c);
        sumP += c;
        *(short *)surf = *(const short *)(list->m_idList + i * 2);
        count++;
    } while (++i < list->m_count);
    ret = hit;
    if (!ret)
        goto out;
    if (a)
        *a = mn;
    if (b)
        *b = mx;
    if (!(kVec4ZeroLenSq > LengthSq(sumN))) {
    sumN.Normalise();
    *normal = sumN;
    sumP = sumP * (1.0f / (float)count);
    *point = sumP;
    CVec4 dir;
    dir = TransformDirection(*(const CMatrix *)invp, sumN);
    CVec4 &lp = c;
    lp = TransformPoint(*(const CMatrix *)invp, sumP);
    float dx, ax, dy, ay, dz, az;
    if (dir.x >= 0.0f) { dx = lp.x - box->b.x; ax = dir.x; } else { dx = box->a.x - lp.x; ax = 0.0f - dir.x; }
    if (dir.y >= 0.0f) { dy = lp.y - box->b.y; ay = dir.y; } else { dy = box->a.y - lp.y; ay = 0.0f - dir.y; }
    if (dir.z >= 0.0f) { dz = lp.z - box->b.z; az = dir.z; } else { dz = box->a.z - lp.z; az = 0.0f - dir.z; }
    float t;
    if (ay * dx < dy * ax) {
        if (az * dx < dz * ax)
            t = dx / ax;
        else
            t = dz / az;
    } else {
        if (az * dy < dz * ay)
            t = dy / ay;
        else
            t = dz / az;
    }
    if (0.005f > t)
        t = 0.005f;
    *push = sumN * t;
    return hit;
    }
    return false;
}


#include "cg1/intersection.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
#include <math.h>
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp)
// The crash-part tuning values read by CollideHingedPartWithWorld / UpdateHingedPart, next to g_crashWheelLever (0x3EBF84). Must not be const.
extern float g_crashPartBounce;         // 0x003EBF6C (.data, 0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (.data, 3.0)
extern float g_crashPartVelDamp;        // 0x003EBF74 (.data, 40.0)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (.data, 0.98)
extern float g_crashPartSwing;          // 0x003EBF7C (.data, 0.05)
extern float g_crashPartKnockOff;       // 0x003EBF80 (.data, 300.0)

// FUNCTION: 0x00126d40 ?CollideHingedPartWithWorld@CVehicle@@QAEXH@Z
// A broken (state 2) part of a crashed car against the gathered triangles: its box (model +0xEA0 + part*0x20) in
// the part's world matrix (part matrix * car matrix). No contact: the hinge angle +0xB0 opens toward the part's
// limit (model +0xAFC) by 5% of it per step. Contact: the part's contact impulse (e = 0.1) at the car-local point
// adds torque to the part; the hinge angle closes by the angle the push-out turns the hinge axis (kind model
// +0xADC: 0 = z, 1 = -z, else x; the component along the axis's own hinge is dropped), not past zero; an impulse
// above 300 sets the part load (damage +0xF90) to 1000, so 0x123000 knocks the part off (DetachPart).
void CVehicle::CollideHingedPartWithWorld(int part)
{
    static const float kBrokenPartKnockOffLoad = 1000.0f;   // 0x003B16CC (must be a static of the function)
    char *c = (char *)this;
    char *body = c + 0xCE0 + part * 0xC0;
    if (CarField<CRumbleHead *>(c, 0x200)->m_count == 0)
        return;
    CMatrix M = (*CarField<CMatrix *>(body, 0xB8)) * (*CarField<CMatrix *>(c, 0x204));
    CMatrix Mw, Minv;               // must be assigned afterwards, not initialised
    Mw = M;
    Minv = M;
    NormaliseLook(&Minv);
    CVec4 pushv, point, normal, v, imp;
    short surf;
    bool hit = BoxContactTriangles(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + (part + 0x75) * 0x20, &Mw, &Minv, CarField<void *>(c, 0x200), &point,
                                   &normal, &surf, 0, 0, &pushv);
    if (hit) {
    v = ((CPlayerCar *)c)->VelocityAt(&point);
    float j = PartContactImpulse((CInertiaView *)body, &normal, &point, &v, 0.1f, &imp);
    const CMatrix &carInv = CarField<CMatrix>(c, 0x70);
    // To car space. The three vectors must be overwritten in place.
    point = TransformPoint(carInv, point);
    pushv = TransformDirection(carInv, pushv);
    imp = TransformDirection(carInv, imp);
    if (j > 0.0f)
        ((CBodyView *)body)->AddTorqueAt(point, imp);
    CVec4 axis;                         // x, y, z are written below (w is never read as a value)

    // Each arm must write the whole axis.
    int kind = CarField<unsigned char *>(CarField<char *>(c, 0xCC0), 0x40)[0xADC + part];
    if (kind == 0) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = 1.0f; pushv.x = 0.0f;
    } else if (kind == 1) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = -1.0f; pushv.y = 0.0f;
    } else {
        axis.x = 1.0f; axis.y = 0.0f; axis.z = 0.0f; pushv.z = 0.0f;
    }
    CVec4 sum = Vec4Add(axis, pushv);
    float turn = AngleBetween(&axis, &sum);
    float &ang = CarField<float>(body, 0xB0);
    if (0.0f > ang) {
        ang += turn;
        if (ang > 0.0f)
            ang = 0.0f;
    } else {
        ang -= turn;
        if (0.0f > ang)
            ang = 0.0f;
    }
    if (j > g_crashPartKnockOff)
        CarField<float>(CarField<char *>(c, 0xCC4), 0xF90 + part * 4) = kBrokenPartKnockOffLoad;
    } else {
        float limit = CarField<float>(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40), 0xAFC + part * 4);
        float &ang = CarField<float>(body, 0xB0);
        if (Abs(ang) < Abs(limit)) {
            ang = limit * g_crashPartSwing + ang;
            if (Abs(ang) > Abs(limit))
                ang = limit;
        }
    }
}
#include "core/vec4init.h"
extern const CVec4F kPartAxisZ;  // 0x0040AE00 (0,0,1,0)


// The fields must be read through CarField at each use, not through references.
// FUNCTION: 0x00122270 PartIntegrate
// Integrates a part body: angular momentum +0x90 += (+0x80 += torque +0x70 * dt); spin +0xA0 = world inverse
// inertia (+0x30 rows) * momentum; the basis rows of the part matrix turn by spin * dt, are orthonormalised, and
// the world inertia is rebuilt as R * (local * R^T); torque and impulse are cleared.
void __stdcall PartIntegrate(char *rec, float dt)
{
    CarField<CVec4>(rec, 0x80) += CarField<CVec4>(rec, 0x70) * dt;
    CarField<CVec4>(rec, 0x90) += CarField<CVec4>(rec, 0x80);
    const CVec4 *I = (const CVec4 *)(rec + 0x30);
    float lx = CarField<CVec4>(rec, 0x90).x;
    float ly = CarField<CVec4>(rec, 0x90).y;
    float lz = CarField<CVec4>(rec, 0x90).z;
    CVec4 xy, z;
    xy.v = _mm_add_ps(_mm_mul_ps(I[0].v, _mm_load1_ps(&lx)), _mm_mul_ps(I[1].v, _mm_load1_ps(&ly)));
    z.v = _mm_mul_ps(I[2].v, _mm_load1_ps(&lz));
    CarField<CVec4>(rec, 0xA0) = Vec4Add(xy, z);
    CVec4 s = CarField<CVec4>(rec, 0xA0) * dt;
    CInertiaView *bv = (CInertiaView *)rec;
    bv->m_basis->row[2] -= Vec4Cross(bv->m_basis->row[2], s);
    bv->m_basis->row[1] -= Vec4Cross(bv->m_basis->row[1], s);
    bv->m_basis->row[0] -= Vec4Cross(bv->m_basis->row[0], s);
    CarField<CMatrix *>(rec, 0xB8)->Orthonormalise();
    const CMatrix *pm = CarField<CMatrix *>(rec, 0xB8);
    CMat3 R, RT;
    R.row[0] = pm->row[0]; R.row[1] = pm->row[1]; R.row[2] = pm->row[2];
    // the transpose, x, y, z only (the w parts of RT are never set)
    RT.row[0].x = R.row[0].x; RT.row[0].y = R.row[1].x; RT.row[0].z = R.row[2].x;
    RT.row[1].x = R.row[0].y; RT.row[1].y = R.row[1].y; RT.row[1].z = R.row[2].y;
    RT.row[2].x = R.row[0].z; RT.row[2].y = R.row[1].z; RT.row[2].z = R.row[2].z;
    CInertiaView *iv = (CInertiaView *)rec;
    // rtb must be a copy of RT, and each product must have a result of its own in a block.
    CMat3 rtb = RT;
    {
        CMat3 t;
        Mat3Mul(&t, rtb, iv->m_local);
        iv->m_world = t;
    }
    {
        CMat3 t;
        Mat3Mul(&t, iv->m_world, R);
        iv->m_world = t;
    }
    CarField<CVec4>(rec, 0x70).v = _mm_setzero_ps();
    CarField<CVec4>(rec, 0x80).v = _mm_setzero_ps();
}

#ifdef B3_WHOLE_PROGRAM
// ONLY-MATCHING: nothing calls this. Because it takes the address of UpdateHingedPart (0x126520), that function keeps all its
// arguments on the stack, as at the original's three calls (0x11C21E, 0x11C6DE, 0x123763). Why the original kept them
// there is not known. 0x11C490 needs it.
void LinkOnly_Pin126520(void (__stdcall **f)(CVehicle *, int, float))
{
    *f = &UpdateHingedPart;
}
#endif

// ==== data this file owns, in the original's order ====
#include "core/vec4init.h"
float g_crashPartBounce = 0.7f;                          // 0x003EBF6C
float g_crashPartDrag = 3.0f;                            // 0x003EBF70
float g_crashPartVelDamp = 40.0f;                        // 0x003EBF74
float g_crashPartSpinKeep = 0.98f;                       // 0x003EBF78
float g_crashPartSwing = 0.05f;                          // 0x003EBF7C
float g_crashPartKnockOff = 300.0f;                      // 0x003EBF80
float g_crashWheelLever = 0.1f;                          // 0x003EBF84
signed char g_crashSettleFrames = 5;                     // 0x003EBF88
CVec4F g_vecZero4A3830(0.0f, 0.0f, 0.0f, 0.0f);         // 0x004A3830 (must be built with zeros, not left empty)
// ==== end of data ====
