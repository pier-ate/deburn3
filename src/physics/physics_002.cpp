// physics_002 (config/tu_split.csv tu 384, 0x127340-0x1319C0): per-part car pose and effects
// (placeholder names). See include/physics/partfx.h. Not yet attempted: most of the range.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/vec4.h"
#include "core/conv.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"

// Index of the part with the given type id, or -1.
static inline int FindPartId(const SPartModel *m, int id)
{
    for (int i = 0; i < m->count; i++) {
        if (id == m->ids[i])
            return i;
    }
    return -1;
}

// FUNCTION: 0x00128830
// Marks the part of the given type id as present.
void CPartFx::MarkPart(int id)
{
    int idx = FindPartId(m_model, id);
    if (idx >= 0)
        m_pose->flags[idx] = 1;
}

// FUNCTION: 0x001289b0
// The anchor point of a part type: types 2 and 3 have their own, the rest come from the model's slots.
CVec4 CPartFx::PartPos(int part)
{
    CONV_STACK_THIS();
    switch (part) {
    case 2:
        return m_50;
    case 3:
        return m_60;
    default:
        return m_model->slot[g_partSlotTable[part]].pos;
    }
}

// FUNCTION: 0x00128fe0
void PosePart(CPartFx *fx, int part)
{
    CMatrix m = fx->m_model->mats[part] * fx->m_pose->mats[part + 0x1C];
    fx->m_pose->mats[part + 0x14] = m;
}

// FUNCTION: 0x0012ac00
void CPartFx::Func_12AC00(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(5, part, 4, 5, a);
    if (t > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (t > g_trackAudio.At<float>(0x598))
                g_trackAudio.Func_14D5F0(pos, t, 0);
            g_trackAudio.Func_14EB00(pos, t);
        }
    }
}

// FUNCTION: 0x0012ac70
void CPartFx::Func_12AC70(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(6, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], t);
}

// FUNCTION: 0x0012acc0
// Unlike its siblings this one passes `a`, not `t`, to the track audio (0x12ACEC reloads [esp+8]).
void CPartFx::Func_12ACC0(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(3, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], a);
}

// FUNCTION: 0x0012ad10
void CPartFx::Func_12AD10(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(2, part, 0, 1, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], t);
}

// FUNCTION: 0x0012e450 (NONMATCHING e8/1a8 load order swapped in both mixes, true block placed before the false return; tried: if-chain, || chain, operand order, const-first, nested ifs)
// True when the car is airborne-ish: not already handled (0x129770), sinking faster than -0.5 and
// m_148 inside the band between the 25/75 mixes of the two model heights.
bool CPartDyn::Func_12E450()
{
    if (Func_129770() || m_150[1] >= -0.5f ||
        m_140.z > m_model->m_e8 * 0.25f + m_model->m_1a8 * 0.75f ||
        m_model->m_e8 * 0.75f + m_model->m_1a8 * 0.25f > m_140.z)
        return false;
    return true;
}

// FUNCTION: 0x0012c5f0
// Latches the bit of every source point whose lookup (0x12C3F0) is above 0.3 into the pose's flags.
void CPartDyn::Func_12C5F0()
{
    SPartSrc *src = m_owner->m_40;
    unsigned char n = src->m_16b6;
    CVec4 *p = src->m_168c;
    unsigned char bit = 1;
    const float thresh = 0.3f;
    if (n) {
        unsigned left = n;
        do {
            if (!(m_pose->m_1016 & bit)) {
                CVec4 v;
                v = *p;
                unsigned char idx = Func_12C3F0(&v);
                if (thresh < m_pose->m_f90[idx])
                    m_pose->m_1016 |= bit;
            }
            bit <<= 1;
        } while (--left);
    }
}

// FUNCTION: 0x0012d280 EdgeDots (NONMATCHING third register param c arrives on the stack in the harness build ([ebp+8], ret 0xc) where the game has EAX/ECX/EDX and ret 8; body otherwise as the game; tried: driver with runtime pointers, __fastcall decl, v2-first, raw _mm_sub_ps, len-vs-0 fix)
void __stdcall EdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *out, float *outNeg)
{
    CVec4 v1 = Vec4Sub(*b, *a);
    CVec4 v2 = Vec4Sub(*c, *a);
    v1.x = 0.0f;
    v2.x = 0.0f;
    float len = v2.NormaliseLength();
    float d = v1.Dot(v2);
    *out = d;
    *outNeg = len - d;
}

// FUNCTION: 0x001292b0
// v clamped between bounds[1] (lower) and bounds[0] (upper), in SSE inline asm like the game's other
// vector helpers (core/vec4.h Lerp): the computed pointers are spilled to a stack slot, the
// parameters named in the asm stay in their stack homes.
CVec4 ClampToBounds(const CVec4 *v, const CVec4 *bounds)
{
    const CVec4 *pa = bounds + 1;
    CVec4 r1;
    __asm
    {
        mov     esi, pa
        mov     edi, v
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r1, xmm0
    }
    CVec4 t = r1;
    const CVec4 *pt = &t;
    CVec4 r2;
    __asm
    {
        mov     esi, bounds
        mov     edi, pt
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r2, xmm0
    }
    return r2;
}

// FUNCTION: 0x0012f9b0 AddHit (NONMATCHING only instruction scheduling: the game computes idx*0x30 (shl ecx,4) before the (idx*3+9)*16 lea, we emit the lea first; registers and loop match; tried: struct-of-vec views, per-field stores, CVec3f struct copy, separate dir pointer, free fn so obj=ESI/dir=EDI)
// Records an impact in the first free hit slot (time <= 0), else the one with the least time left.
void __stdcall AddHit(const float *dir, CPartDyn *obj, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    CONV_STACK(t);
    int i;
    int idx = 0;
    float best = 3.4028235e38f;
    for (i = 0; i < 4; i++) {
        if (obj->m_hits[i].dirTime.w <= 0.0f) {
            idx = i;
            break;
        }
        if (obj->m_hits[i].dirTime.w < best) {
            best = obj->m_hits[i].dirTime.w;
            idx = i;
        }
    }
    obj->m_hits[idx].pos = *pos;
    CVec3f *d = (CVec3f *)&obj->m_hits[idx].dirTime;
    *d = *(const CVec3f *)dir;
    obj->m_hits[idx].dirTime.w = t;
    obj->m_hits[idx].kind = 3;
}
