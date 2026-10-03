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
    CMatrix m;
    LookAt(&m, fwd, up);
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
