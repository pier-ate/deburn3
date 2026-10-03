// Traffic-TU car helpers (config/tu_split.csv tu 382, 0x121BC0-0x127080): matrix and torque
// helpers, part detachment. Placeholder names.
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"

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
