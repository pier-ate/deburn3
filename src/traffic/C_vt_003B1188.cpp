// Traffic-TU car helpers (config/tu_split.csv tu 382, 0x121BC0-0x127080): matrix and torque
// helpers, part detachment. Placeholder names.
#include <string.h>
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/c_vt_003b1188.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"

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
// FUNCTION: 0x00121c00 (NONMATCHING the return slot arrives on the stack here but in EBX in the original, so the frame and the shuffle scheduling differ; tried: inline_depth(0) with open-coded cross macro vs header inlines, caller shapes `CMatrix m = f()` vs assignment, three body variants)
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

// FUNCTION: 0x00125a50
void __stdcall DetachPart(CCarEntity *car, int part)
{
    char *state = &CarDamage(car)->m_partState[part];
    if (*state == PART_DETACHED) {
        *state = PART_GONE3;
        CCarView *other = CarMgrFind(&g_carMgr, (CCarView *)car, part, 1);
        if (!other) {
            CarDamage(car)->m_partState[part] = PART_DETACHED;
            return;
        }
        other->Func_106F20();
        g_trackAudio.Func_14FC30(part, &other->m_matrix->row[3], 100.0f);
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

// FUNCTION: 0x00125cf0 (NONMATCHING the original widens the two byte fields with `xor eax,eax; mov al,[x]; and eax,0xff; jl` (dead signed test), this build emits movzx + test; tried: `& 0xFF` on int, (char)/(unsigned char) casts, unsigned-char temporaries, forceinline accessor, while vs do-while)
bool CCarView::Func_125CF0(bool flag)
{
    if (m_212) {
        int v = m_190 & 0xFF;
        if (v >= 0 && v <= 0x20)
            return true;
    }
    if (flag) {
        int i = m_numWheels;
        if (i != 0) {
            do {
                i--;
                if (m_wheels[i].m_63 && m_damage->m_4AC[i] != 3) {
                    int w = m_wheels[i].m_60 & 0xFF;
                    if (w >= 0 && w <= 0x20)
                        return true;
                }
            } while (i != 0);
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

// FUNCTION: 0x00121eb0 (NONMATCHING the load of m_basis is scheduled before the diagonal stores instead of after them; tried: CMat3 operator= vs struct copy, copy-from-copy, float* diagonal stores, row-pointer stores, stdcall stand-ins)
void CInertiaView::Init(float a, float b, float c)
{
    m_local.row[0].x = a;
    m_local.row[0].y = 0.0f;
    m_local.row[0].z = 0.0f;
    m_local.row[1].x = 0.0f;
    m_local.row[1].z = 0.0f;
    m_local.row[1].y = b;
    m_local.row[2].x = 0.0f;
    m_local.row[2].y = 0.0f;
    m_local.row[2].z = c;
    CMat3 r;
    r = *m_basis;
    CMat3 rt;
    rt = r;
    Mat3Transpose(&rt);
    m_world = Mat3Mul(m_local, rt);
    m_world = Mat3Mul(r, m_world);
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

// FUNCTION: 0x00125bf0 (NONMATCHING the zeroing loop over the per-part vectors is strength-reduced to a base 0x10 lower than the original's (eax = +0xD60 vs +0xD50) and the numWheels test is scheduled before the lea; tried: pointer-walk vs indexed wheel loop, w[-1..3] vs w[0..4] bases, struct-array form, ternary vs if/else)
void C_vt_003B1188::Reset()
{
    CVtCar::Reset();
    void **p = (void **)((char *)this + 0x894);
    for (int i = 0; i < m_numWheels; i++, p += 0x30)
        *p = (i < 2) ? m_CA0 : m_CB0;
    CPartEffects *fx = (CPartEffects *)((char *)m_damage + 0x300);
    fx->Func_12FEE0(m_def, m_damage);
    CTrailState *t = Trail();
    CopyTrailState(t, (CTrailState *)((char *)m_def->m_layout + 0x1060));
    for (int i = 0; i < m_def->m_layout->m_numParts; i++) {
        CVec4 *w = (CVec4 *)((char *)this + 0xD50 + i * 0xC0);
        w[-1].v = _mm_setzero_ps();
        w[0].v = _mm_setzero_ps();
        w[1].v = _mm_setzero_ps();
        w[2].v = _mm_setzero_ps();
        w[3].v = _mm_setzero_ps();
    }
    t->m_hdr.arr[1] = t->m_b;
    t->m_hdr.arr[0] = t->m_a;
    t->m_hdr.arr[2] = t->m_c;
    t->m_hdr.arr[3] = t->m_d;
    t->m_hdr.arr[4] = t->m_e;
    m_116C = 9999.0f;
}

#ifdef B3_MVP
// ---- MVP drafts (round 13): the car physics set-up reached from ResetEntityTable / InitRacerSlot. The harness
// driver has no stand-ins for their callees, so they are only built for the MVP link. Offsets are raw. ----
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270 (src/vehicle/C_vt_003B1108.cpp)
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }

// FUNCTION: 0x00121d70 (NONMATCHING MVP draft from the disassembly; rec on the stack, ret 4; not tried for a match)
// Resets one part record (0xC0 bytes at car+0xCE0): the world tensor from the identity, the mass 260.
int __stdcall ResetPartRecord(CInertiaView *rec)
{
    CMat3 id;
    id.row[0].x = 1.0f; id.row[0].y = 0.0f; id.row[0].z = 0.0f;
    id.row[1].x = 0.0f; id.row[1].y = 1.0f; id.row[1].z = 0.0f;
    id.row[2].x = 0.0f; id.row[2].y = 0.0f; id.row[2].z = 1.0f;
    CMat3 id2 = id;
    rec->m_world = Mat3Mul(rec->m_local, id);
    rec->m_world = Mat3Mul(id2, rec->m_world);
    char *r = (char *)rec;
    memset(r + 0x60, 0, 0x50);
    CarField<float>(r, 0xB0) = 0.0f;
    CarField<float>(r, 0xB4) = 260.0f;
    CarField<int>(r, 0xB8) = 0;
    CarField<int>(r, 0xBC) = 0;
    return 0;
}

// FUNCTION: 0x00121f80 (NONMATCHING MVP draft from the disassembly; rec=EAX, box=ECX; not tried for a match)
// The part's inverse inertia from its box (min at +0, max at +0x10) and mass (+0xB4).
void SetPartInertia(CInertiaView *rec, const float *box)
{
    float hx = box[0] > -box[4] ? box[0] : -box[4];
    float hy = box[1] > -box[5] ? box[1] : -box[5];
    float hz = box[2] > -box[6] ? box[2] : -box[6];
    float m = CarField<float>(rec, 0xB4);
    float a = 1.0f / ((hy * hy + hz * hz) * m * 0.5f);
    float b = 1.0f / ((hx * hx + hz * hz) * m * 0.5f);
    float c = 1.0f / ((hx * hx + hy * hy) * m * 0.5f);
    rec->Init(a, b, c);
}

struct CRumbleHead { int m_0; char *m_4; char *m_8; };
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0
extern char g_rumblePoolA[];            // 0x005A3AB0
extern char g_rumblePoolB[];            // 0x005A52B0
extern CVec4 g_vecZero4A3830;           // 0x004A3830 (zero vector)

// FUNCTION: 0x00122500 (NONMATCHING MVP draft from the disassembly; car=ESI; not tried for a match)
// First-time set-up of a car's physics body (boot, from Func_110280 / ResetNetState): the shared rumble head at
// +0x200, the body reset, six default wheels and the inertia defaults.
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
    for (int i = 0; i < 6; i++) {
        char *w = c + 0x820 + i * 0xC0;
        CarField<float>(w, 0x6C) = 1.0f;
        CarField<float>(w, 0x70) = 1.0f;
        CarField<float>(w, 0x50) = 29.0f;
        CarField<int>(c, 0xCC8 + i * 4) = 0;
    }
    CarField<char>(c, 0x1169) = 0;
    CarField<char>(c, 0x116A) = 0;
    CarField<float>(c, 0xCA0) = 0.0f;
    CarField<float>(c, 0xCB0) = 0.0f;
    CarField<float>(c, 0x1164) = 0.0f;
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0xCAC) = 0.2f;
    CarField<float>(c, 0xCA8) = 60000.0f;
    CarField<float>(c, 0xCA4) = 5000.0f;
    CarField<float>(c, 0xCBC) = 0.2f;
    CarField<float>(c, 0xCB8) = 60000.0f;
    CarField<float>(c, 0xCB4) = 5000.0f;
    CarField<char>(c, 0x1352) = 1;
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

// FUNCTION: 0x00122710 (NONMATCHING MVP draft from the disassembly; car=ESI; not tried for a match)
// Clears a car's physics state (wheels, parts, contacts) before its set-up.
void Func_122710(CVehicle *car)
{
    char *c = (char *)car;
    if (!Func_109270((CRumbleSlot *)car))
        return;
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

// FUNCTION: 0x00122830 (NONMATCHING MVP draft from the disassembly; this=ESI, def and damage on the stack, ret 8)
// Binds the car to its definition (def: +0x40 the model data) and damage state: wheels, part records, the
// part effects, the inertia box and the trail state.
void CVehicle::Func_122830(const void *defp, const void *damagep)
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
    for (; i < CarField<char>(c, 0x1169); i++) {
        char *w = c + 0x820 + i * 0xC0;
        ((CWheelRec *)w)->Reset();
        char *src = dmg + i * 0x40;
        CarField<char *>(c, 0xCC8 + i * 4) = src;
        CarField<int>(w, 0x70) = CarField<int>(src, 0);
        CarField<int>(w, 0x6C) = CarField<int>(src, 0x14);
        CarField<int>(w, 0x50) = CarField<int>(dmg, 0x4D0 + i * 4);
    }
    for (; i < 6; i++)
        CarField<float>(c, 0x894 + i * 0xC0) = 0.0f;
    ((SCarPartFx *)(dmg + 0x300))->Func_1318F0((SCarDefinition *)def, (SCarDamage *)dmg);
    CarField<char>(c, 0x20C) = 2;
    CarField<float>(c, 0x1C0) = 0.0f;
    CarField<float>(c, 0x1C4) = 0.0f;
    CarField<float>(c, 0x1C8) = 0.0f;
    CarField<int>(c, 0x1CC) = CarField<int>(CarField<char *>(def, 0x40), 0x14);
    model = CarField<char *>(def, 0x40);
    CarField<CVec4>(c, 0x1D0) = CarField<CVec4>(model, 0xE80);
    CarField<CVec4>(c, 0x1E0) = CarField<CVec4>(model, 0xE90);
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
        CInertiaView *rec = (CInertiaView *)(c + 0xCE0 + k * 0xC0);
        ResetPartRecord(rec);
        CarField<int>(rec, 0xB0) = CarField<int>(CarField<char *>(def, 0x40), 0xAFC + k * 4);
        rec->m_basis = (CMat3 *)(dmg + 0x180 + k * 0x40);
        CarField<int>(rec, 0xBC) = 0;
        SetPartInertia(rec, (const float *)(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + 0xEA0 + k * 0x20));
    }
    CarField<char>(c, 0x116A) = CarField<char>(c, 0x1169);
    char *d = CarField<char *>(c, 0xCC4);
    d[0x1014] = 0;
    CarField<float>(c, 0x1164) = 0.0f;
    CarField<char>(c, 0x1160) = 0;
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0x1F8) = 0.0f;
    CarField<float>(d, 0x490) = 0.0f;
    CarField<float>(d, 0x494) = 0.0f;
    CarField<float>(d, 0x498) = 0.0f;
    CarField<float>(d, 0x49C) = 9999.0f;
    memset(c + 0x11D0, 0, 0x60 * 4);
    CarField<char>(c, 0x1350) = 0;
    CarField<char>(c, 0x1351) = 0;
    d[0x1016] = 0;
    CarField<int>(d, 0x1024) = 0;
    d[0x1023] = 0;
    d[0x1015] = 0;
    d[0x1017] = 0;
    d[0x1019] = 0;
    d[0x1018] = 0;
    d[0x101A] = 0;
    memset(d + 0xFF0, 0, 0x20);
    CarField<char>(c, 0x116B) = 0;
    memset(c + 0x11B0, 0, 0x20);
    CarField<char>(c, 0x1353) = 0;
    CarField<char>(c, 0x1354) = 0;
}

// ---- Round 51: the crash kick (MVP draft). ----
#include "vehicle/carentity.h"
extern float g_worldTime;               // 0x0060EA20 world clock
static const float kCrashKickLong = 1.2f;   // 0x0041A500 (.data; 1.2 in the image and at run time)
static const float kCrashKickScale = 10.0f; // 0x0041A504 (.data; 10 in the image and at run time)

// FUNCTION: 0x00125100 CSlotCar::Func_125100 (NONMATCHING MVP draft from the disassembly; this=ESI, ret 0xC)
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
    CVec4 pt = m[3];
    float d = 0.0f;
    bool side = false;
    if (flags & 8) {
        d = 0.0f - CarField<float>(c, 0x1D0);
        side = true;
    } else if (flags & 4) {
        d = 0.0f - CarField<float>(c, 0x1E0);
        side = true;
    }
    if (side) {
        pt.x += m[0].x * d; pt.y += m[0].y * d; pt.z += m[0].z * d; pt.w += m[0].w * d;
    }
    if (flags & 0x21) {
        d = CarField<float>(c, 0x1D8);
        pt.x += m[2].x * d; pt.y += m[2].y * d; pt.z += m[2].z * d; pt.w += m[2].w * d;
        scale = kCrashKickLong * scale;
    } else if (flags & 0x42) {
        d = CarField<float>(c, 0x1E8);
        pt.x += m[2].x * d; pt.y += m[2].y * d; pt.z += m[2].z * d; pt.w += m[2].w * d;
        scale = kCrashKickLong * scale;
    }
    if (0.0f > m[1].y) {
        d = CarField<float>(c, 0x1D4) * 0.8f;
        pt.x += m[1].x * d; pt.y += m[1].y * d; pt.z += m[1].z * d; pt.w += m[1].w * d;
    }
    float k = kCrashKickScale * CarField<float>(c, 0x1F0) * scale;
    CVec4 imp;
    imp.x = dir.x * k; imp.y = dir.y * k; imp.z = dir.z * k; imp.w = dir.w * k;
    float a, b;
    char *dmg = CarField<char *>(c, 0xCC4);
    if (!(flags & 0xE0)) {
        a = 0.0f;
        b = 1.0f;
        dmg[0x1015] |= 6;
    } else {
        a = 1.0f;
        b = 0.0f;
    }
    if (!(flags & 0x90)) {
        CVec4 saved = CarField<CVec4>(c, 0x110);
        ((CCarEntity *)c)->ApplyForce(imp, pt);
        CarField<CVec4>(c, 0x110) = saved;
    } else {
        CVec4 &f = CarField<CVec4>(c, 0x110);
        f.x += imp.x; f.y += imp.y; f.z += imp.z; f.w += imp.w;
    }
    dmg = CarField<char *>(c, 0xCC4);
    CarField<float>(dmg, 0xFF0) = a;
    CarField<float>(dmg, 0xFF4) = b;
    CarField<float>(dmg, 0xFF8) = 0.0f;
    CarField<float>(CarField<char *>(c, 0xCC4), 0xFFC) = g_worldTime;
    bool state1 = CarField<unsigned char>(c, 0x215) == 1;
    CarField<char>(c, 0x20E) = 0;
    g_trackAudio.Func_151490((const CVec3f *)&pt, state1, scale);
}
#endif // B3_MVP
