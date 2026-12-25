// Traffic-TU car helpers (config/tu_split.csv tu 382, 0x121BC0-0x127080): matrix and torque
// helpers, part detachment. Placeholder names.
#include <string.h>
#include <math.h>
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/c_vt_003b1188.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "core/matrix.h"                    // TransformPointsInline: the game inlines the SSE asm transform
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall

// FUNCTION: 0x00121bc0
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up)
{
    CONV_STACK_ASM(fwd);
    CMatrix m = LookAt(fwd, up);
    m.row[3] = pos;
    return m;
}

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// The hidden return slot arrives in EBX only because every caller reaches it through the forwarding
// MakeBasisCall wrapper (core/basis.h, esc44/esc232); a direct call from a caller holding the CMatrix result
// temporary pushes it.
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

// FUNCTION: 0x00125380
void CCarView::Func_125380(int flags, float b, int unused)
{
    CONV_STACK(unused);
    char *p = (char *)m_matrix;
    if ((flags & 0x60) == 0) {
        if (flags & 0x80)
            p += 0x20;
        else
            p += 0x10;
    }
    ((CSlotCar *)this)->Func_125100(flags, b, p);
}

// Six collision planes (three vertices and a unit normal each) that 0x125490 and 0x125790 write into a car.
struct SEnvPlane { CVec4 a, b, c, n; };         // 0x40
struct SEnvPlanes
{
    char      pad[0x11D0];
    SEnvPlane pl[6];                            // +0x11D0
    bool      m_1350;
    bool      m_1351;
};

extern const float g_k3B1A20[];         // 0x003B1A20  0.707f (LTCG pool, read opaque: the game loads it into a register once)

// One collision plane of 0x125790: n = unit((p - q) x (p - r)).
#define ENV_TRI(dst, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         CVec4 tn;         tn.v = cr;         tn.Normalise();         (dst).a.v = pp;         (dst).b.v = (Q).v;         (dst).c.v = (R).v;         (dst).n.v = tn.v;     }

#define ENV_NORM(n, P, Q, R)     {         __m128 pp = (P).v;         __m128 tb = _mm_sub_ps(pp, (R).v);         __m128 ta = _mm_sub_ps(pp, (Q).v);         __m128 cr;         CROSS(cr, ta, tb);         (n).v = cr;         (n).Normalise();     }

// h1d 229 -> MATCH: each corner in its own block with its scale factors copied to block-scoped floats first, then
// `_mm_mul_ps(v, _mm_load1_ps(&f))` on them (CVec4::operator*(float) copies each factor at its product into one shared
// slot; the game stores them all first, each to its own: 229 -> 48); the six corners are one array, whose dead element
// stores keep the game's frame (44 -> 0). 0.707f is read as g_k3B1A20[0] at each use (a named k: 62 to 90).
// FUNCTION: 0x00125490
void CCarView::Func_125490(const CVec4 *q, CVec4 *p, const CVec4 *n)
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
void __stdcall EnvChannelApply(bool flag, CEnvChannel *ch, CSlotCar *car, void *target)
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
        box->pl[2].n.v = nv.v;          // (the scoped temp, not a named destination pointer, gives the game's lea order)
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

// esc665 (esc500/esc568 wrapper): DetachPart sits in the aligned context of 0x123000's callers (that is what keeps its
// `car` on the stack, as in the game), and its direct CarMgrFind call passed that context on to BindMgrObj 0x1069C0,
// which lost `part` = ECX in the whole-program link. Cut here and at 0x123000's own CarMgrFind call
// (playercarrumble.cpp CrashFindWheel), not at 0x123000's callers (esc661/esc663: that also freed DetachPart).
static __forceinline CCarView *DetachFindPart(CCarView *car, int part)
{
    return CarMgrFind(&g_carMgr, car, part, 1);
}

// esc687: the same cut for the crash-kind sound. Called straight from DetachPart, CTrackAudio::Func_14FC30 handed the
// aligned context on to Func_14FE60 0x14FE60, which lost `pos` = EBX in the whole-program link (hubscan:
// playercarrumble.obj at depth 3, path 0x11BE50 -> 0x123000 -> 0x125A50 -> 0x14FC30 -> 0x14FE60).
static __forceinline void DetachSound(int part, CCarView *other)
{
    g_trackAudio.Func_14FC30(part, &other->m_matrix->row[3], 100.0f);
}

// FUNCTION: 0x00125a50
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
        other->Func_106F20();
        DetachSound(part, other);
    }
}

// FUNCTION: 0x00125ac0
void CCarView::Func_125AC0()
{
    if (!m_damage->m_1023 && m_damage->m_1024) {
        m_damage->m_1023 = 1;
        for (int i = 0; i < *m_damage->m_1024; i++) {
            CCarView *c = CarMgrFind(&g_carMgr, this, i, 2);
            if (!c)
                break;
            c->Func_106F20();
        }
    }
}

// FUNCTION: 0x00125cf0
bool CCarView::Func_125CF0(bool flag)
{
    char tmp2;
    {
        int i;
        {
            if (m_212) {
                tmp2 = m_190;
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
                            if (m_damage->m_4AC[i] != 3) {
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
bool __stdcall Func_125D70(CCarView *car, bool flag, float limit)
{
    if (car->m_212 && car->m_198) {
        if (AngleBetween(&car->m_170, &g_vecUp) < limit)
            return true;
    }
    if (!flag)
        return false;
    int i = car->m_numWheels;
    if (i != 0) {
        do {
            i--;
            if (car->m_wheels[i].m_63 && car->m_damage->m_4AC[i] != 3) {
                // the vector at wheel + 0x840 sits just before the wheel record's +0x30 block
                if (AngleBetween((const CVec4 *)((char *)car + 0x840 + i * 0xC0), &g_vecUp) < limit)
                    return true;
            }
        } while (i != 0);
    }
    return false;
}

static inline int &FlowCounter(CFlowRecord &r) { return *(int *)((char *)&r + 0x1038); }

// FUNCTION: 0x00125b30
void C_vt_003B1188::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_20E = false;
        if (g_flowRecords[0].m_1049 && value == g_flowRecords[0].m_slot) {
            FlowCounter(g_flowRecords[0])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[0].Func_164080((CFlowCar *)this);
        }
        if (g_flowRecords[1].m_1049 && m_armValue == g_flowRecords[1].m_slot) {
            FlowCounter(g_flowRecords[1])++;
            if (m_control != 1 && m_control != 2 && m_control != 3)
                g_flowRecords[1].Func_164080((CFlowCar *)this);
        }
        m_116B = 0;
        m_116C = m_matrix->row[3].y;
    }
}

// FUNCTION: 0x001253c0
void CCarView::Func_1253C0(bool arg)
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
                unsigned char *st = &m_damage->m_4AC[idx + 6];
                if (*st == 0 || *st == 1)
                    *st = 2;
            } else {
                m_damage->m_F78[idx + 6] = 1000.0f;
            }
        }
    }
    for (int i = 0; i < m_numWheels; i++) {
        unsigned char *st = &m_damage->m_4AC[i];
        if (*st == 0 || *st == 1)
            *st = 2;
        if (!arg)
            m_damage->m_F78[i] = 2.0f;
    }
}

// FUNCTION: 0x00121eb0
// esc368: Mat3Mul is an out-pointer API: one named t for both products, read back through the returned
// pointer, gives the game's single result slot (frame 0x9c); the row[2].x zero through the second copy
// (row2) puts the b store before it.
void CInertiaView::Init(float a, float b, float c)
{
    // stores through row-pointer copies: the game loads m_basis only after the diagonal stores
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
    m_00 = zero;
    m_10 = zero;
    m_20 = up;
    m_30.v = _mm_setzero_ps();
    m_40.v = _mm_setzero_ps();
    m_54 = 0.0f;
    m_58 = 0.0f;
    m_5C = 0.0f;
    m_60 = 0.0f;
    m_64 = 0.0f;
    m_68 = 0.0f;
    m_78 = 0;
    m_A0 = 0;
    m_A1 = 0;
    m_A2 = 0;
    m_A4 = 0;
    m_A5 = 0;
    m_A6 = 0;
    m_A7 = 0;
    m_90 = 0;
    m_94 = -1.0f;
    m_B0 = 0;
    m_B2 = 0;
    m_B3 = 0;
    m_B4 = 0;
    m_74 = 0.0f;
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

// FUNCTION: 0x00125bf0
// esc141: the wheel loop indexes from `this` inside the body with an if/else store (the pointer IV is set
// up after the guard), and the part loop walks a `char *b` from `this` with the absolute offsets
// (base +0xD50 and the game's add-before-inc order).
void C_vt_003B1188::Reset()
{
    CVtCar::Reset();
    for (int i = 0; i < m_numWheels; i++) {
        void **p = (void **)((char *)this + 0x894 + i * 0xC0);
        if (i < 2)
            *p = m_CA0;
        else
            *p = m_CB0;
    }
    CPartEffects *fx = (CPartEffects *)((char *)m_damage + 0x300);
    fx->Func_12FEE0(m_def, m_damage);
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

// ---- The car physics set-up reached from ResetEntityTable / InitRacerSlot (MVP round 13 drafts, matched in
// round M8). Offsets are raw. ----
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270 (src/vehicle/C_vt_003B1108.cpp)
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }
struct CRumbleHead { int m_0; char *m_4; char *m_8; };
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0
extern char g_rumblePoolA[];            // 0x005A3AB0
extern char g_rumblePoolB[];            // 0x005A52B0
extern CVec4 g_vecZero4A3830;           // 0x004A3830 (zero vector)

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
// esc390 (45 -> MATCH): the first two inverse inertias go into a CVec4 local (that is the `and esp,-16`, no
// dead CVec4), the third is a plain float, and the squares are z2, y2, then x2 after inv.x: the CVec4 member
// stores fix the a, b, c evaluation order (plain locals let LTCG compute the stack argument c first), and
// the square order sets the MaxF result slots (x/y/z at +0x1C/+0x18/+0x14). All-CVec4 inv.x/y/z: 40.
// The part's inverse inertia from its box (min at +0, max at +0x10) and mass (+0xB4).
void SetPartInertia(CInertiaView *rec, const float *box)
{
    float hx = MaxF(box[0], 0.0f - box[4]);
    float hy = MaxF(box[1], 0.0f - box[5]);
    float hz = MaxF(box[2], 0.0f - box[6]);
    float z2 = hz * hz, y2 = hy * hy;
    CVec4 inv;                          // esc390: the first two results in a CVec4 (its `and esp`)
    inv.x = 1.0f / ((y2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float x2 = hx * hx;
    inv.y = 1.0f / ((x2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float c = 1.0f / ((x2 + y2) * CarField<float>(rec, 0xB4) * 0.5f);
    rec->Init(inv.x, inv.y, c);
}

// FUNCTION: 0x001220f0
// The contact impulse of a part body (part=EAX, n=ECX, ret 0x10; j in XMM0): j = -(1 + e)(n.v) / (1/mass +
// n.((I^-1 (r x n)) x r)), r = point - the part position, I^-1 the world tensor rows +0x30, mass +0xB4;
// out = n * |j|. The part-body twin of Func_106720 (src/vehicle/C_vt_003B1108.cpp).
float __stdcall PartContactImpulse(CInertiaView *part, const CVec4 *n, const CVec4 *point, const CVec4 *v, float e,
                                   CVec4 *out)
{
    __m128 nv = n->v;                   // n stays in XMM1 for the final scale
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
    float aj = fabsf(j);                // the x87 intrinsic (scheduled into), not the asm Abs
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&aj));
    return j;
}

// m5s (7 forms, 11 holds): BLOCK_BORDER before the +0x1160 group, the record loop or the +0x1169 store, with the game's store order 36-44, with
// this one 30: the three constants are then loaded after the zero stores.
// FUNCTION: 0x00122500
// Matches since m8s: the stores in the game's order with three BLOCK_BORDERs, the three constants read volatile (each border and
// each volatile read is needed). The notes below are from before. (3 moved stores:`+0x1352 = 1` comes out first (game: just before +0x1160) and +0x1164 after the +0xCA0 records (game: before +0x1168); the +0xCA0 records as a 2-trip loop + the +0x1164 store after them keep the game's XMM numbers; writing +0x1352 first fixed the constant load order (15 -> 11); tried: +0x1352 at every tail position (before the loop 7, after it 18), +0x1164 at every position with +0x1352 first/after the call, zero in the record loop, float-array/struct views, flat stores; suspect: +0x1352/+0x1164 belong to a different store group (inline helper or other object view); esc156: a second driver site (the game's four all pass car = ESI, no constants): unchanged; esc278: +0x1352 just before +0x1160 (15) or before the record loop (13), plain source order with +0x1164 after +0xCB0 (34), chained `x1164 = xCB0 = xCA0 = 0.0f` (right-to-left gives the game's CA0, CB0, 1164 store order, but the zero's XMM0 is then reused for 0.2 and the three constants shift down: 34); the game keeps 0.2/60000/5000 in XMM1-3, loaded before the zero stores; best score 11)
// First-time set-up of a car's physics body (car=ESI; boot, from Func_110280 / ResetNetState): the shared
// rumble head at +0x200, the body reset, six default wheels and the inertia defaults.
// esc326 class: store scheduling (+0x1352 and +0x1164 placement vs the hoisted XMM constant loads); not retried.
// f38d (11, unchanged): +0x1352 just before +0x1160 with the rest as below 15 (the immediate store sinks behind
// the four BL stores and the three constant loads lose their hoist); the game's store order written out 34; the
// zero stores as a 2-trip loop before +0x1164 28; ONE record loop with the zero store inside (first, last, or
// ascending offsets), +0x1164 / +0x1168 after it 23-25 (19 with +0x1352 first): the unrolled stores keep their
// per-record order, so the game's CA0, CB0 pair is not one loop over whole records. The XMM numbers need the zero
// live at the 0.2 load (zero XMM0, 0.2 XMM1, 60000 XMM2, 5000 XMM3), which only a +0x1164 store after the record
// stores gives; the game then has that store ahead of them.
void Func_122500(CVehicle *car)
{
    char *c = (char *)car;
    CarField<char>(c, 0x215) = 0;
    CarField<int>(c, 0x204) = 0;
    CarField<CRumbleHead *>(c, 0x200) = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    Func_109270((CRumbleSlot *)car);
    // The six wheels at +0x820 (0xC0 each) and their damage slots at +0xCC8. m8s: the first and the last wheel are written
    // out, so the border (load of 29.0) and the constants of the +0xCA0 records can stand between their stores, as in the game.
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
    // Volatile reads: the loads stay where they are written (XMM2, XMM3, XMM1); as literals or plain reads they sink (12-14).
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
// Clears a car's physics state (car=ESI; wheels, parts, contacts) before its set-up. Returns Func_109270's
// result (the caller 0x110420 ignores it).
bool Func_122710(CVehicle *car)
{
    char *c = (char *)car;
    bool ok = Func_109270((CRumbleSlot *)car);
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

// ---- Round 13 draft, harness-visible since p561 (the driver links with /FORCE:UNRESOLVED). Offsets are raw. ----

// esc66 (esc44 wrapper): called straight from Func_122830's aligned body, SCarPartFx::Func_1318F0's callee
// PartProbeExtents 0x131780 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void BindPartFx(char *dmg, const void *def)
{
    ((SCarPartFx *)(dmg + 0x300))->Func_1318F0((SCarDefinition *)def, (SCarDamage *)dmg);
}

// f5a: Func_122830 clears three floats from one zeroed XMM value (_mm_store_ss; was the helper ZeroVec3). As plain `= 0.0f`
// stores VC shares ONE zero register between these and the 0.0f stores at the end of Func_122830, a web that spans the part
// loop's calls and so is coloured after the short 9999.0f one (zero XMM1 / 9999 XMM0; the game XMM0 / XMM1, with the tail's
// xorps at its first use). The game's two zeros are separate values.
// h3d (18 holds, 15 more forms): other spellings of the record / slot / basis addresses and of the +0x1CC load: 18;
// the basis through the re-read +0xCC4 81, the wheel source pointer named after Reset 24, +0x20C after ZeroVec3 31.
// m5s: 6 reached (58 builds), not used because it is not 0: `__m128 zero = _mm_setzero_ps(); BLOCK_BORDER(still)` in front of the
// first +0x20C store, then the three _mm_store_ss written out, puts the `def` reload after the xorps as in the game. Left: in the wheel
// loop's pre-header the game has lea edi between the two spill stores. As written it comes after both; with an `int *wp` walker
// started at +0x890 inside `if (count > 0) { .. do {} while }` it comes before both (also 6).
// FUNCTION: 0x00122830 ?Func_122830@CVehicle@@
// Matches since m8s: m5s's zero in front of a BLOCK_BORDER (12 -> 6) + the wheel loop with walked health and wheel
// pointers in a guarded do-while (6 -> 0). The notes below are from before. (i4v 18 -> 12:the part record indexed at every use instead of a `rec` pointer; left: two loads / stores one step early (`[esp+0x18]` at +0x55, `[ebp+8]` at +0xFB). f5a 39 -> 18: ZeroVec3 for +0x1C0..+0x1C8 (above) fixes all 18
// register rows and the tail xorps position, and the +0x20C store no longer needs its slot; left, 6 moved rows:
// `mov ecx,[ebp+8]` (def, for the +0x1CC store) sits before the xorps in ours, after it in the game, and in both
// loop pre-headers the game's `lea edi,[..]` comes before the last spill store, ours after. Tried, all 18: the
// zero value declared before the +0x20C store, +0x20C through the slot again, ZeroVec3 by three references, the
// +0x1C0 pointer taken before BindPartFx; worse: stores first then +0x20C 31, `_mm_set_ss(0.0f)` 42, a CVec4 zero
// read as .x 38, the tail's thirteen zero stores through _mm_store_ss instead 28; no change at 39 before the
// split: pointer-returning Zero3/Set3/Set4 helpers for the +0x490/+0xFF0/+0x1000 groups, a reference-returning
// store of 9999, a 9999 local, a `still` local / `(float)0` / `0.0` for the three stores. Earlier, esc622 73 -> 45: the wheel pair through `int *wp =
// &w+0x70` (the game's w+0x70 loop base; alone 65, with the next one 55), `+0x20C = 2` and the +0x1164/+0x1160
// tail stores through named slots; left: zero in XMM1 / 9999 in XMM0 (game XMM0 / XMM1) everywhere, two spill
// stores order; no effect: a 0x1C0 float pointer, a 9999 local, +0x116A slot; v[3] = 9999 95. History: p561 promoted draft from the disassembly; this=ESI, def and damage on the stack, ret 8; esc426 228 -> 77: the damage pointer +0xCC4 re-read at every use (never cached), the 0x490/0xFF0/0x1000 float groups through one pointer each (the game keeps the dead `add eax,0x490`), BindPartFx's args read from the members, the 0xE80 box through a pointer, Func_1318F0 stand-in defined in the harness; left: the wheel loop's base register is w+0x70 in the game (ours w+0x6C), the `+0x20C = 2` store scheduled before the 0x1C0 floats, the game returns `mov al,1` (bool return: MERGE ITEM, vehiclesim.h + 2 stand-ins), XMM0/XMM1 swap of 0 and 9999)
// f38d (18, unchanged): all three differences are one independent instruction placed a slot earlier in the game:
// both loop pre-headers set the record pointer (`lea edi`) before the LAST spilled induction store (wheel loop: the
// +0xCC8 slot address; part loop: the dmg+0x180 basis pointer), and the xorps comes before the `def` reload. Tried:
// part loop with m_basis stored before +0xB0 (33) or +0xBC first (43), the basis pointer as a local at the top of
// the body, as `&((CMatrix *)(dmg + 0x180))[k]`, rec named after the ResetPartRecord call (all 18, same code); wheel
// loop with the +0xCC8 store after the wp stores (33), before Reset (54) or last (48).
// Binds the car to its definition (def: +0x40 the model data) and damage state: wheels, part records, the
// part effects, the inertia box and the trail state.
bool CVehicle::Func_122830(const void *defp, const void *damagep)
{
    char *c = (char *)this;
    char *def = (char *)defp;
    char *dmg = (char *)damagep;
    Func_109270((CRumbleSlot *)this);
    CarField<char *>(c, 0xCC4) = dmg;
    CarField<char *>(c, 0xCC0) = def;
    CarField<char *>(c, 0x204) = def;
    char *model = CarField<char *>(def, 0x40);
    CarField<char>(c, 0x1169) = model[0xD];
    int i = 0;
    // m8s: the health and wheel pointers are walked, the damage record and its slot indexed; a do-while behind the test,
    // so the two pointers are set up behind the branch and the slot's address after them (the game's order)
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
    // the zero stands in front of the block border, so `def` is loaded after it (m5s: no C++ form found)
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
        struct SPartRec { char b[0xC0]; };      // the part records at +0xCE0, indexed at every use (i4v: 18 -> 12)
        ResetPartRecord((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k]);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xB0) = CarField<int>(CarField<char *>(def, 0x40), 0xAFC + k * 4);
        ((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k])->m_basis = (CMat3 *)(dmg + 0x180 + k * 0x40);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xBC) = 0;
        SetPartInertia((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k], (const float *)(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + 0xEA0 + k * 0x20));
    }
    CarField<char>(c, 0x116A) = CarField<char>(c, 0x1169);
    CarField<char *>(c, 0xCC4)[0x1014] = 0;
    float *f1164 = &CarField<float>(c, 0x1164);    // esc622: both through slots stay before +0x1168 (55 -> 45)
    *f1164 = 0.0f;
    char *b1160 = &CarField<char>(c, 0x1160);
    *b1160 = 0;
    // esc426: the damage pointer (+0xCC4) is re-read after every store through it (the game never caches it);
    // the float groups are written through one pointer each.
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

// ---- Round 51: the crash kick (promoted m15). ----
#include "vehicle/carentity.h"
extern float g_worldTime;               // 0x0060EA20 world clock
// .data, not .rdata: tunables (1.2 / 10 in the image and at run time); loaded before the scale they multiply.
float g_crashKickLong = 1.2f;           // 0x0041A500
float g_crashKickScale = 10.0f;         // 0x0041A504

// FUNCTION: 0x00125100 ?Func_125100@CSlotCar@@
// Matches since i4a: Func_151490 takes (pos, t, flag), so the scale is pushed after the flag's compare is evaluated
// (i4v's finding). The notes below are from before, when the flag came second (13; best score then).
// (f4c: a __forceinline wrapper (+0x20E store, then the Func_151490 call) with the compare as its argument gives the same code (13); 12 lines in the last 15 instructions, scheduling only: the game compares the state byte in memory (`cmp byte ptr [esi+0x215],1; sete cl`) after the world-time store and loads the scale for its push after that store; ours loads the byte into a register and the scale earlier. Body, frame (and esp,-16; 0x50), branch layout, kick slot and XMM use otherwise equal; tried: state1 inline/early/ternary/char, 900 s permuter, p591: bool field / bool-only / !(!=1) / int cast / volatile ptr / scale copy / byte ptr local / 0x20E store order (all 12-13 lines); sv50_10: CONV_STACK(scale) / CONV_STACK_ASM(scale) no change; suspect: instruction selection of the byte compare, cmp-mem form when the load is not coalesced with the sete register; best score 13; this=ESI, ret 0xC)
// f38d (13, unchanged; 30 more forms): `cmp byte ptr [m],imm` + setcc with instructions between them occurs once
// in the game's code (here; build/agent_f38d/findpat.py lists the 10 cmp-byte-memory + setcc sites). Ours always
// splits the byte load off and hoists it; the game keeps the compare whole right after the +0xFFC store and does
// not hoist the `scale` reload above that store either. Same code (13): the +0x20E store before the call statement
// with the compare inline / a bool local / a char local / a ternary, char / bool / bit-field / uchar-local views of
// +0x215, a `vol` copy of scale, `*(&scale)`, a `float &` for the scale update. 12 (the game's cmp, mov, push, sete
// order, but the byte load first and the +0xFFC store sunk behind the push): the compare before the +0xFFC store
// statement. Worse: +0x20E before the time store / the kick stores 21, the compare before the kick stores 35, an
// if-set bool 23, a masked dword test 14, scale's address into _mm_load1_ps 118. The x1.2 update through an inline
// `float &` helper or a `float *` (scale made address-taken, to keep its reload behind the +0xFFC store): 13.
// f42a (13, diagnostics only, build/agent_f42a/gen_125100.py): the byte load stays split from its compare with
// the +0x20E store removed (17), the +0xFFC store removed (23), a literal scale (26) and an int-wide +0x20E store
// (16), so neither store nor the scale push is what separates them. ptrescape's ESCAPES-OURS rows for ApplyForce /
// Func_151490 are not the cause either (the rows are in the last 6 instructions, after both pointers are dead).
// 0x120F30 has the same field pair as `m_20E = (m_216 == -1)` (cmp byte [esi+0x216],0xff; sete dl; store).
// The crash kick of a car: an impulse dir * 10 * mass (+0x1F0) * scale at a body point picked by the flags
// (8/4: the side box extents +0x1D0/+0x1E0 along -right; 0x21/0x42: front/back +0x1D8/+0x1E8 along fwd, scale
// x1.2; upside down: +0x1D4 * 0.8 along up). Flags 0x90 add the impulse to the force +0x110, otherwise only its
// torque is applied (ApplyForce, then +0x110 restored). Sets the damage block's kick state (+0xCC4 -> +0xFF0,
// +0xFFC time, +0x1015 |= 6 for flags without 0xE0) and plays the crash sound.
void CSlotCar::Func_125100(int flags, float scale, void *dirp)
{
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
    CVec4 imp;                          // ApplyForce's copy; the force add uses the value (kept in XMM0)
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
    g_trackAudio.Func_151490((const CVec3f *)&pt, scale, state1);
}

#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_frameTime;                              // 0x0060EA1C
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// The wheels as this function sees them (t7x): two member arrays of the car. Written as m_wheels[i] / m_wheelMatrix[i] at every use, the stores to a
// wheel are free of the matrix pointers and both loop pointers are set up in the game's order (26 -> 12); a wheel reference or raw offsets do neither.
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

// FUNCTION: 0x00125e20 (t7x 141 -> MATCH, 40 builds, on m10s's scratch form of 23)
// The equal arms and the volatile read are needed for the match (without: vR 136, t1 6, mag 167). COMPUTED: slotorder.py: t1's slot stands behind k5's only if
// `* k5` is evaluated in front of `* t1`, so `mag` is written first and the arms of `mag += edge` keep both statements in place; `edge = 0.0f` numbers
// edge in front of mag (operand order of the sum); regorder.py: with `stiff` as a web the frame time is coloured before c2.
// History: i1v 498 climb builds and h3d 476 toggle combinations 141.
// h2d 280 -> 141: `at = Vec4Add(up, P)` (operand order, the largest step), `G = (-1.0f / len) * mag`, the two impulse scales
// written inside the product, `up` before `pivot`, fwd assigned before right, vF a const reference to the Dot result.
// About 700 combinations of term parentheses, orders and named products tried. Left: the home of `right` (see w51i) and the scalar slots.
// w51i (280, unchanged): the register diff starts at `right`: the game holds it in XMM3 and the Dot temp / 999.0 / vR^2 sum in XMM4 (so len
// stays in XMM4 to the end: `mulss xmm0,xmm4`, `divss xmm0,xmm4`), ours holds right in XMM4 and the short webs in XMM3 (len reloaded
// from its slot). Declaring `CVec4 fwd, right` first: same code; `const CMatrix &frame = i < 2 ? A : *bm` for both rows: 396 (worse);
// escadd.py over g_frameTime/g_crashWheelLever/g_worldTime/g_trackAudio: no change. Lead: `right` needs a higher allocation priority than
// the short temporaries (one more use?).
// w49o 336 -> 280 (instruction count 358 = the game's): the two ApplyImpulse calls share their argument locals as the game does
// (slots 0x148/0x158 are `imp` and `at` for both calls, `up` is reused: `CVec4 imp = right * side; .. imp = fwd * lon;`
// `at = Vec4Add(pivot, up)`); the vector slot table (slotrefs.py) now agrees with the game from 0x138 up. Left: the scalar
// slots (ours len at the lowest slot, the game's coneNeg/ratio/k5; the game reloads len from a register, ours from
// the slot) and scheduling. Tried: 999.0f as an opaque g_k3B1A24[0] (336 -> 347: the game's two loads are separate
// instances, keep the literal), `roll = radius * spin` (same code).
// esc193: 596 -> 334. The driver now links with the game's inliner thresholds, so TransformPoint 0x13CA0 is called
// out of line (the blockscan cluster `movaps add lea push lea mov movaps call`); the wheel radius is read from the
// wheel at each use (a local gave `1/r` reciprocal-multiply CSE and a slot), and the wheel pointers are indexed per
// iteration (their set-up then follows the count guard as in the game). Left: register homes of right/fwd in the
// Dot block, the slip-curve and impulse blocks' scheduling; best score 334.
// Older note (first attempt, written from the disassembly): the game takes car in ESI and a stack frame of 0x1e8 with
// the loop's wheel pointer at [esp+0x24]; ours takes car in EBX (0x1f8), the stand-in Rotation 0x11900 is called
// with the axis in ECX (the game: EAX, slot pushed) and the first spin store/clamp is folded into one store.
// Not tried yet: separate store of speed/radius before MinF, a stand-in Rotation with the game's convention
// (see harness/ai/C_vt_003B1204.vec4.cpp HarnessRotUser), CONV on the car pointer.
// One crash step for the wheels of a wrecked car (car=ESI; from CVehicle::CrashStep 0x123000): every wheel that
// is still on and not blown off (damage +0x4AC) spins down to the speed of the ground under it, and a friction
// force from a slip curve (an integral of sin over the slip angle, scaled by the frame rate) is applied twice:
// sideways along the wheel's right row at the wheel's contact point, and along the wheel's forward row at the
// body origin (both a little above the ground, +0.1 along the body's up row). The front wheels (w < 2) use the
// body matrix turned by the steering (+0x1164) and the stiff constants; the rear wheels the plain body matrix
// and constants scaled by the speed.
void Func_125E20(CVehicle *car)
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
        float vr = *(MATCH_VOLATILE float *)&vR;            // one read of the home, as in the game; a plain read 136 (t7x)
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
            if (0.5f > x)
                x = 0.5f;
            else if (x > 1.0f)
                x = 1.0f;
            c3 = x * 500000.0f;
            c2 = x * 6.0f;
        }
        float inv = 1.0f / (g_frameTime * 60.0f);
        float stiff = inv * c3;
        float t1 = car ? stiff : stiff;                     // equal arms: `stiff` is a web, so its product takes the copy of `inv` (t7x)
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
        float edge = 0.0f;                                  // numbered in front of `mag` (t7x)
        float mag = (car ? mc * t2 : mc * t2) * k5;         // equal arms: see the note above (t7x)
        edge = ((ang - -0.4f) / roll) * t1 * len * 0.5f;
        if (car)                                            // equal arms (t7x)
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

// ---- Round 70: the broken-part contact (state-2 parts swing and are knocked off); BoxContactTriangles promoted p561. ----
#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
extern CVec4 g_boxClipMin;            // 0x0040A5E0 .data (1000, 1000, 1000, 0)
extern CVec4 g_boxClipMax;            // 0x0040A5F0 .data (-1000, -1000, -1000, 0)
static inline void MvpSet4(CVec4 &v, const float *f) { v.x = f[0]; v.y = f[1]; v.z = f[2]; v.w = f[3]; }


// ClipTriangleAabb 0x1B0C00 (src/cg1/math/math_001.cpp), expanded in BoxContactTriangles: the game inlines it
// there (three ClipPolyAxis calls, x / z / y slabs; its tmp[15] is the lowest frame slot) and keeps the real
// function for its other callers. w52a: a TU-local __forceinline copy; the three calls written out in the loop
// gave 475 only (frame order clip < tmp), the helper's own tmp is what puts tmp lowest.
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

// h1d (65 holds, 13 forms): `return ClipPolyAxis(..)` in the clip helper, `if (n >= 3) {..}`, `i` declared outside: 65;
// hit / count declared after the vectors 72 / 73 (both 92), swapped 67; unsigned i 69; `count == 0` test 82; the axis 0
// through an exposed local 86. Left: the zero kept in EAX at the loop head.
// h3d (65 holds; about 800 toggle combinations): best 60, with `return false` (not 0) in the first two exits of the clip
// helper and `if (n == 0) continue;`; not used, the zero in EAX at the loop head stays.
// FUNCTION: 0x00107950 ?BoxContactTriangles@@
// (history: m10s 65 -> MATCH: a memset-made zero (`nil`) for `count`, the empty-list test and its return value, so that the constant 0
// is no longer kept in EAX over the loop (46); the empty list returns at once and the do-while stands behind `if (!hit)`, which VC folds
// but which keeps the later vector helpers out of line (without it 469); the no-hit exit shares the empty list's return through
// `ret` (without it 1, one jump target). w57c 202 -> 65, insns 369 vs 373: no `tri` local, `list->m_4 + i * 0x40` re-read at each of the three uses (the game reloads list->m_4 after every call; the offset i*0x40 is then a strength-reduced IV in the slot [ebp-0x24] ranked above the list-pointer temp, and its init `mov [ebp-0x24],eax` lands after the zero-trip jle as in the game: 202 -> 91; `return hit` where the game reads the byte [ebp-1] (91 -> 88); `CVec4 dir; dir = TransformDirection(..)` (declare, then assign: the game copies the result out of the return slot [ebp-0x100], 88 -> 77); the box-space point `lp` is a reference to the function-level centroid `c` (one slot [ebp-0x20] for both, the game's), assigned after the call: 77 -> 65, and a separately declared `CVec4 lp; lp = ..` costs the frame (124). Left: the loop head keeps a zero in EAX (`jmp +0x65; xor eax,eax` before the loop top, `push eax` for ClipPolyAxis's axis 0, the tri pointer temp in ECX) where the game has `push 0` and EAX free for the pointer temp, and the clip-loop alignment pad that follows (+4 insns); explicit zero-trip guards (`if (list->m_0 > 0)`, `> i`) load m_0 first (90), declared offsets `int off` + `i++, off += 0x40` give a separate frame slot and a store before the jle (91); older, w52a 557 -> 202: ClipTriangleAabb expanded through a TU-local __forceinline helper; CVec4 mn/mx/c assigned (operator= = movaps) not copy-constructed (union copy = four int moves); `*push = sumN * t`; the true path nested inside `if (!(kVec4ZeroLenSq > LengthSq(sumN)))` with one trailing `return false` (the game's `ja` to a shared xor al,al + epilogue; a separate early return cloned the epilogue); the compares written `ay * dx < dy * ax` (the game evaluates the left operand first: register order); the inverse matrix is read through `(const CMatrix *)invp` at every use, a named `inv` local/reference made VC hoist and spill [ebx+0x10]; `hit`/`count` declared first (zero register EAX). Left (202): zero register / pointer homes in the entry (EAX/ECX/EDX rotated), the offset slot [ebp-0x24] vs ours [ebp-0x80] (game ranks the running list offset high), dir/lp return-slot reads (game reads [eax] after TransformDirection into [ebp-0x100] then copies), the *point store position; older: esc461 863 -> 571: the game's vector forms (.data CVec4 clip bounds g_boxClipMin/Max, movaps zero stores, operator+= sums, collisionhull.h Vec4Min/Vec4Max asm, operator*(float) centroid, matrix.h asm TransformDirection (dead) + TransformPoint in the loop, LengthSq, no early `m_0 < 1` return); harness C_vt_003B1188.clip.cpp now links the real ClipPolyAxis/ClipTriangleAabb (were unresolved). Left: the game inlines ClipTriangleAabb (three ClipPolyAxis calls, XMM6/XMM7 bounds); ours calls it (conv verdict flags it); hand-expanding the three calls gave 862 -> 859 on the old body, -inlT80+ is worse TU-wide (tsweep); the bounds init is int-copied in ours (movaps in the game); p561 draft from the disassembly; ten stack arguments, caller-pop)
// Box against a gathered triangle list: each triangle is taken into the box's space (inv), clipped to the box
// (ClipTriangleToBox's x/z/y slabs); a kept polygon adds its triangle normal (+0x30) to the normal sum, its
// centroid (in world space through m) to the point sum, and its corners 1..n-1 to the min/max (a/b); surf is the
// last kept triangle's surface. Out: the mean point, the normalised normal sum and the push-out along it, scaled
// by the smallest face distance of the box along the local normal (at least 0.005). Returns the hit flag.
bool BoxContactTriangles(void *boxp, CMatrix *m, void *invp, void *listp, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push)
{
    // t4: no CONV_STACK pins on the ten pointer parameters (g17 rule 2: a pin escapes the pointee in the callers);
    // whole-program 571 -> 557 here and 0x126D40 455 -> 447
    const CAabb *box = (const CAabb *)boxp;
    const CRumbleHead *list = (const CRumbleHead *)listp;
    // esc461: the game's vector forms throughout: the clip bounds are .data CVec4s (movaps), the zero
    // stores are movaps, the sums use operator+=, the bounds the collisionhull.h minps/maxps asm, the
    // centroid operator*(float), and the triangle normal / centroid go through the matrix.h asm transforms.
    int nil;                                       // zero, made this way so that VC does not treat it as a constant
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
    CVec4 c;                                       // w57c: the centroid, and the box-space point after the loop (one slot)
    int i = 0;
    bool ret;
    if (list->m_0 <= nil) {
        ret = *(bool *)&nil;
    out:
        return ret;
    }
    if (!hit) do {                          // always true here
        // w57c: no `tri` local: list->m_4 + i * 0x40 is re-read at each use
        CVec4 poly[3];
        TransformPointsInline((const CMatrix *)invp, poly, (const CVec4 *)(list->m_4 + i * 0x40), 3);
        CVec4 clip[32];
        int n = ClipTriangleAabbInline(clip, poly, box);
        if (n < 3)
            continue;
        hit = true;
        sumN += ((const CVec4 *)(list->m_4 + i * 0x40))[3];
        c = clip[0];
        for (int k = 1; k < n; k++) {
            c += clip[k];
            mn = Vec4Min(mn, clip[k]);
            mx = Vec4Max(mx, clip[k]);
        }
        c = c * (1.0f / (float)n);
        CVec4 ln = TransformDirection(*(const CMatrix *)invp, ((const CVec4 *)(list->m_4 + i * 0x40))[3]);   // the game computes it and never reads it
        (void)ln;
        c = TransformPoint(*m, c);
        sumP += c;
        *(short *)surf = *(const short *)(list->m_8 + i * 2);
        count++;
    } while (++i < list->m_0);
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


#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
#include <math.h>
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
// The crash-part tunables: a block of .data floats beside g_crashWheelLever (0x3EBF84), each read from memory
// by Func_126D40 / Func_126520 (f39d: they were `static const float` stand-ins that fold into pool literals).
extern float g_crashPartBounce;         // 0x003EBF6C (.data, 0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (.data, 3.0)
extern float g_crashPartVelDamp;        // 0x003EBF74 (.data, 40.0)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (.data, 0.98)
extern float g_crashPartSwing;          // 0x003EBF7C (.data, 0.05)
extern float g_crashPartKnockOff;       // 0x003EBF80 (.data, 300.0)
static const float kBrokenPartKnockOffLoad = 1000.0f;   // 0x003B16CC

// FUNCTION: 0x00126d40 ?Func_126D40@CVehicle@@QAEXH@Z (f35a 2 -> MATCH: the impulse is transformed in place like point and
// pushv, and each kind arm writes axis.y itself (x, y, z per arm). VC merges the three identical y stores into the one store
// after the join, but the frame order counts them: axis gets two more IL references and its slot (shared with v) ranks
// before imp's four. With one `axis.y = 0.0f` after the arms the in-place form put imp before v/axis (16).
// f34a 52 -> 2 notes: the game has five
// CVec4 slots, pushv 0x10, point 0x20, v/axis 0x30, imp 0x40, normal/call temporaries/sum 0x50: the contact point and the push-out
// are transformed IN PLACE (`point = TransformPoint(carInv, point)`: separate lp/lpush locals shared the return temporaries' slots
// and cost a sixth slot, 52 -> 11), and v and imp are declared at function scope with the other out-vectors (block-scope imp in
// place = last slot, 11; function-scope imp in place = before v/axis, 16; function scope with a separate limp = the right order, 2).
// Tried for the last 2: imp in place with v reused as the axis (16), `sum = axis; sum += pushv` (16), in-place inline helpers (16),
// limp at function scope (2), sum at function scope (no change); dropping one imp reference (diagnostic) gives the game's order,
// so the game's imp has one IL reference fewer than our in-place form or v/axis one more.
// w48e 447 -> 52: the game's four hinge-angle |.| are the x87 core/maths.h Abs() (`movss [esp+8]; fld; fabs; fstp`), not
// fabsf (Abs alone 447 -> 479); the contact path is the fall-through (`if (hit) {..} else {hinge opening}`, the game's no-contact block
// sits last); the part model pointer is re-read at each use, no `model` local (the game reloads [esi+0xCC0] in both arms); `sum` is one
// addps; `kind` is an int widened from the byte (movzx eax / test eax); `axis` is left uninitialised (x/y/z written in the arms, the
// game copies nothing from v: 130 -> 69); `ang` through a reference (the game stores at the join: 69 -> 52);
// older: esc448 523 -> 455; draft from the disassembly;
// this=ESI, part on the stack, ret 4)
// esc448: Mw/Minv assigned from M with CMatrix::operator= (the game's 4 movaps loads, 8 stores): the copy-constructed
// form was a `rep movsd`, whose ESI/EDI pushed `this` to EBX (conv now SAME). Left: the frame is 0x40 bigger
// (0x158 vs 0x118: the game reuses a dead matrix's slots), so most rows are stack-slot/moved.
// A broken (state 2) part of a crashed car against the gathered triangles: its box (model +0xEA0 + part*0x20) in
// the part's world matrix (part matrix * car matrix). No contact: the hinge angle +0xB0 opens toward the part's
// limit (model +0xAFC) by 5% of it per step. Contact: the part's contact impulse (e = 0.1) at the car-local point
// adds torque to the part; the hinge angle closes by the angle the push-out turns the hinge axis (kind model
// +0xADC: 0 = z, 1 = -z, else x; the component along the axis's own hinge is dropped), not past zero; an impulse
// above 300 sets the part load (damage +0xF90) to 1000, so 0x123000 knocks the part off (DetachPart).
void CVehicle::Func_126D40(int part)
{
    char *c = (char *)this;
    char *body = c + 0xCE0 + part * 0xC0;
    if (CarField<CRumbleHead *>(c, 0x200)->m_0 == 0)
        return;
    CMatrix M = (*CarField<CMatrix *>(body, 0xB8)) * (*CarField<CMatrix *>(c, 0x204));
    CMatrix Mw, Minv;               // esc448: assigned with CMatrix::operator= (4 movaps each); copy-constructed = rep movsd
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
    // the contact point and the push-out go to car space in place (the game's slots)
    point = TransformPoint(carInv, point);
    pushv = TransformDirection(carInv, pushv);
    imp = TransformDirection(carInv, imp);
    if (j > 0.0f)
        ((CBodyView *)body)->AddTorqueAt(point, imp);
    CVec4 axis;                         // x, y, z are written below (w is never read as a value)

    // each arm writes the whole axis; VC merges the three y stores into one after the join (f35a)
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

// p566: harness-visible (Func_126520 below uses these)
// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; matrix=ESI; src/net/C_vt_003AC6E8.cpp)
extern CVec4 g_40ADE0;                  // 0x0040ADE0 (1,0,0,0) .data axes, passed by address (esc465)
extern CVec4 g_40ADF0;                  // 0x0040ADF0 (0,1,0,0)
#include "core/vec4init.h"
extern SVec4Init g_40AE00Data;  // 0x0040AE00 (0,0,1,0)
#define g_40AE00 ((CVec4 &)g_40AE00Data)
extern CVec4 g_gravity4;                // 0x0040A8A0 (0, -20, 0, 0) .data; defined in src/vehicle/C_vt_003B1108.cpp (esc487/esc489)
static const float kPartBangVolume = 100.0f;        // 0x003A2928


// (PartIntegrate is harness-built, p535_sym)

// h1d 148 -> MATCH (w52a 574 -> 148: packed SSE throughout): the momentum factors go to float locals first, then
// _mm_mul_ps / _mm_load1_ps on them (three slots stored before the products: 148 -> 53); the matrix pointer is re-read
// after Orthonormalise (46); the fields are read through CarField each time, not through CVec4 & locals, so the game's
// reloads after the stores stay (29); x + y summed in a named vector before Vec4Add with z (4); one block-scoped result
// per Mat3Mul call (0).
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
    // the game builds the transpose from x, y, z only (the w lanes of RT stay as they are)
    RT.row[0].x = R.row[0].x; RT.row[0].y = R.row[1].x; RT.row[0].z = R.row[2].x;
    RT.row[1].x = R.row[0].y; RT.row[1].y = R.row[1].y; RT.row[1].z = R.row[2].y;
    RT.row[2].x = R.row[0].z; RT.row[2].y = R.row[1].z; RT.row[2].z = R.row[2].z;
    CInertiaView *iv = (CInertiaView *)rec;
    // b = a copy-constructed RT (rep movsd, 0xC dwords); each product has its own block-scoped result (they share
    // RT's slot, and the game sets up the slot's address again for the second call)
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

// esc687 (esc568 wrapper): Func_126520 is an aligned frame; called straight from it, CTrackAudio::Func_14FC80
// 0x14FC80 lost its EBX `pos` to the stack in the whole-program link (hubscan: this object, depth 1).
static __forceinline void PartBangSound(const CVec4 *pos, float volume)
{
    g_trackAudio.Func_14FC80(pos, volume);
}

// h9v 491 -> 54 (stack slots only, code the same): the part's fields through `body` at each use (no tq / carInv / pm
// locals: 285), one variable for each vector the game turns in place (gravity, velocity) and for the previous velocity /
// force (123), the y arm's destination pointer read again (54), the axis row a variable in a later block, whose slot
// Length()'s temporary then shares (m1w, 0).
// FUNCTION: 0x00126520 ?Func_126520@@
// History: i5v, not kept: the LookBasis arm's copy through a
// `CMatrix *&` gives 38 but no longer spills the pointer before the call as the game does (0x126C6B); `v` per
// arm 60, names and declaration orders of nine locals no effect; older: f39d 517 -> 497: the four part tunables 0x3EBF6C..0x3EBF78 are .data globals (g_crashPartBounce / Drag / VelDamp / SpinKeep) read from memory, not `static const float`; w52a: 517 unchanged;the game's PartIntegrate (0x122270) dt arrives in XMM2, ours XMM4 until that body's scalar-copy order matches (conv line DIFF xmm); `carInv` declared first (before `body`): 524, reverted; the game pushes ebx, then esi/edi late (shrink-wrapped) with car=EBX, carInv (&car+0x70)=EDI, slot pointer ESI, ours car=EDI, carInv=EBX; esc465 1050 -> 518: driver PIN_FUNC (ours took car in EAX; the game is all-stack, ret 0xC); the hinge-limit half rewritten from the disassembly: each kind measures and clamps in its own arm (three SignedAngleAbout sites with the .data axes g_40ADE0/F0/AE00 by address, Rotation 0x11900 + operator* 0x116E0 per limit), LengthSq inline, `.v` copies (axisRow, keep, old/pv, P/wp/vel out of the return slots), mom *= k as operator*=, the mass re-read for the velocity damping; harness: SignedAngleAbout, LookBasis (was MISSING: opaque call) and Func_14FC80 stand-ins, the driver's second PartIntegrate call site removed, PartIntegrate __stdcall (ret 4 as the game). Left: car EDI vs the game's EBX (carInv EBX vs EDI), kind kept in EDI (game reloads it from [esp+0x20]), PartIntegrate dt XMM3 vs XMM2 (its own body), Func_14FC80 pos ECX vs EBX (reading pos after the stand-in's call sent it to the stack), 73 stack-slot rows. Older: esc452: basis arms copy-construct then assign (game rep movsd + 4 movaps, tail-merged into one copy; a shared by-value helper gives one copy but scores 1065-1079) 1070 -> 1050. MVP draft from the disassembly, harness-visible (p566); car, part, dt on the stack, ret 0xC; esc193: game inliner thresholds in the driver (TransformPoint out of line) 1542 -> 1316, the torque head (mid, gravity, three tq += cross) as CVec4 operators 1316 -> 1057; the hinge-limit half (from +0x394) is still structurally off; tried: gl and lv read through .v (retslot: after TransformDirection 0x31330 the game reads [eax]), P through .v (neutral), lv-only/both variants (worse); suspect: entry homes (game car=EBX, ours ESI) and the hinge-limit half; best score 1070)
// One step of a broken (state 2) part hanging on its hinge: torques at the hinge mid point (model +0xEA0/+0xEB0
// part boxes) from gravity (0,-20,0) * mass, from the change of the point's velocity (* -40 mass) and a quadratic
// drag (-3 |v| v), all in car space; the torque off the hinge axis (kind model +0xADC: 0 = x, 1 = y, else z) is
// dropped; momentum kept at 98%; PartIntegrate; then the hinge angle is limited to [min(0, +0xB0), max(0, +0xB0)]
// (a turn back past the limit, momentum * -0.7 and a bang sound for the player's car), the hinge position kept
// and the basis rebuilt about the axis row from before the step.
void __stdcall Func_126520(CVehicle *car, int part, float dt)
{
    char *c = (char *)car;
    char *body = c + 0xCE0 + part * 0xC0;
    char *model = CarField<char *>(CarField<char *>(c, 0xCC0), 0x40);
    int kind = (unsigned char)model[0xADC + part];
    const CVec4 &ha = *(const CVec4 *)(model + (part + 0x75) * 0x20);
    const CVec4 &hb = *(const CVec4 *)(model + 0xEB0 + part * 0x20);
    // esc193: CVec4 operators as in the game (packed addps/mulps/cross), not per-lane scalars.
    CVec4 mid = Vec4Add(ha, hb) * 0.5f;
    CVec4 P;
    P.v = TransformPoint(*CarField<CMatrix *>(body, 0xB8), mid).v;
    // The force, the velocity and the hinge vector are each one variable that is turned or reused in place (the
    // game's stack slots), and the part's fields are read through `body` every time.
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
    {   // m1w: the axis row is a variable of its own in a block of its own, so it shares a stack slot with Length()'s
        // temporary above, as in the game (one variable with the hinge point 54, `axis` in the function's own scope 127)
    // esc465: the game re-reads the matrix pointer for each row and copies it with movaps (.v).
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
    // esc465: each kind measures and clamps on its own (the game has three SignedAngleAbout sites with the
    // .data axes passed by address, and a Rotation 0x11900 + operator* 0x116E0 per limit and kind).
    CVec4 v;
    CMatrix R;
    if (kind == 0) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.x = 0.0f;
        if (!(LengthSq(v) < kVec4ZeroLenSq)) {
            float a = SignedAngleAbout(&v, &g_40AE00, &g_40ADE0);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(g_40ADE0, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(g_40ADE0, a - lo);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            }
        }
    } else if (kind == 1) {
        v.v = CarField<CMatrix *>(body, 0xB8)->row[2].v;
        v.y = 0.0f;
        if (!IsNearZero(v)) {
            float a = SignedAngleAbout(&v, &g_40AE00, &g_40ADF0);
            if (a > 180.0f)
                a -= 360.0f;
            if (a > hi) {
                R = CMatrix::Rotation(g_40ADF0, a - hi);
                *CarField<CMatrix *>(body, 0xB8) = *CarField<CMatrix *>(body, 0xB8) * R;
                clamped = true;
            } else if (lo > a) {
                R = CMatrix::Rotation(g_40ADF0, a - lo);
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
        CMatrix mc = m;            // game: rep movsd copy-construct, then 4 movaps (esc452; the game tail-merges
        *CarField<CMatrix *>(body, 0xB8) = mc;    // this copy with the LookBasis arm's)
    } else if (kind == 1) {
        CMatrix *pm = CarField<CMatrix *>(body, 0xB8);
        CMatrix *dst = CarField<CMatrix *>(body, 0xB8);    // read on its own: one pointer keeps &row[2] / &row[3]
        *dst = MakeMatrix(axis, pm->row[3], pm->row[2]);   // over the call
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

#ifdef B3_WHOLE_PROGRAM
// g16 (g9 / g11 link-only form): Func_126520 0x126520 keeps its declared __stdcall in the game (car, part and dt
// all pushed, ret 0xC, at its three call sites 0x11C21E / 0x11C6DE / 0x123763). Nothing in the image explains
// that: no dword equals the address (g12), and `part` is used like a register parameter (first uses `lea
// ecx,[eax+eax*2]`, a register index; no R2 reason), which LTCG passes in EAX for this body in the whole-program
// link (in the unpinned harness it took car in EAX, esc465). So the declared convention is kept (R1) by something
// the linker removed. With this pin and the one for CVehicle::Func_11AEF0 in vehicle/playercarrumble.cpp,
// CPlayerCar::Func_11C490 0x11C490 MATCHes in the whole-program link. The harness driver has its own PIN_FUNC.
void LinkOnly_Pin126520(void (__stdcall **f)(CVehicle *, int, float))
{
    *f = &Func_126520;
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
float g_crashPartBounce = 0.7f;                          // 0x003EBF6C
float g_crashPartDrag = 3.0f;                            // 0x003EBF70
float g_crashPartVelDamp = 40.0f;                        // 0x003EBF74
float g_crashPartSpinKeep = 0.98f;                       // 0x003EBF78
float g_crashPartSwing = 0.05f;                          // 0x003EBF7C
float g_crashPartKnockOff = 300.0f;                      // 0x003EBF80
float g_crashWheelLever = 0.1f;                          // 0x003EBF84
SVec4Init g_40AE00Data = { 0.0f, 0.0f, 1.0f, 0.0f };     // 0x0040AE00
CVec4 g_vecZero4A3830;                                   // 0x004A3830
// ==== end of data ====
