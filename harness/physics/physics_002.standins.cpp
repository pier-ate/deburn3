// Stand-ins for physics_002's callees outside the batch.
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "../audio/audio_015.callees.cpp"      // Func_14D5F0, Func_14EB00 (matching conventions)

// 0x14D5F0 (defined in src/audio/audio_015.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
void CTrackAudio::Func_14D5F0(const CVec4 *pos, float t, bool zero)
{
    CONV_STACK(pos); CONV_STACK(t); CONV_STACK(zero);
    g_cs1 = m_randA;
    g_fp();
    g_cs1 = (int)pos + (int)t + (int)zero;
}

volatile int g_p2a, g_p2b, g_p2sh;
volatile float g_p2f;

// 0x14ECB0 CTrackAudio::Func_14ECB0: this=EAX, pos=EBX (direct, never written), t=XMM0, caller-pop.
// pos only gets EBX if no caller up the chain has an aligned frame (see the driver's CallPartPos).
void CTrackAudio::Func_14ECB0(const CVec4 *pos, float t)
{
    g_csf = t * 5.0f;
    g_p2a = m_randA;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_p2a += i + j; }
    g_csf = pos->x + pos->y;
}

// ---- p35_phys ----
CVec4 g_p35v;
// 0x12C3F0: this=EAX, one stack dword, ret 4; realigns the stack (a CVec4 local). A leaf using
// xmm0-xmm4 only (the caller keeps its 0.3 constant in xmm5 across the call).
CVec4 g_p35a, g_p35b, g_p35c, g_p35d, g_p35e;
unsigned char CPartDyn::Func_12C3F0(const CVec4 *v)
{
    CONV_STACK(v);
    g_p2a = (int)m_owner->pad00;
    CVec4 loc;
    loc = *v;
    __m128 a = _mm_mul_ps(loc.v, g_p35a.v);
    __m128 b = _mm_mul_ps(a, g_p35b.v);
    __m128 c = _mm_add_ps(b, g_p35c.v);
    __m128 d = _mm_sub_ps(c, g_p35d.v);
    __m128 e = _mm_mul_ps(d, _mm_add_ps(a, g_p35e.v));
    g_p35v.v = _mm_add_ps(_mm_add_ps(e, c), _mm_mul_ps(b, d));
    float f;
    _mm_store_ss(&f, g_p35v.v);
    return (unsigned char)(int)f;
}
// ---- p47_hot ----
// 0x12A210: the real body is in src/physics/physics_002.cpp (p363_phys).

// ---- p74_phys ----
#include "common/align.h"
// 0x12E4D0: this=EAX, no stack arguments; realigns the stack.
void CPartDyn::Func_12E4D0()
{
    ALIGN_NEED();
    g_p2a = (int)m_owner;
    g_fp();
    g_p2b = (int)m_pose;
}

// ---- p215_phys ----
#include "vehicle/crashprops.h"
// 0x10C3B0: a=EAX, b=ECX, axis on the stack; realigns the stack.
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis)
{
    CONV_STACK(axis);
    ALIGN_NEED();
    g_p2f = a->x + b->x;
    g_fp();
    return axis->x + g_p2f;
}

// ---- p287_phys ----
// 0xBFB50 LookBasis (dir=EAX, up=ECX, hidden return slot in EBX; an 8-aligned frame).
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    ALIGN_NEED();
    g_p2a = (int)&dir;
    g_p2b = (int)&up;
    g_fp();
    m.row[0] = up;
    m.row[2] = dir;
    m.row[1] = dir;
    return m;
}

// ---- p323_phys ----
// 0x14D8A0 (defined in src/audio/audio_015.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
void CTrackAudio::Func_14D8A0(const CVec4 *pos, void *x, bool zero)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(zero);
    g_cs2 = m_randB;
    g_fp();
    g_cs2 = (int)pos + (int)x + (int)zero;
}
// ---- p342_phys ----
// 0x14DB50 (defined in src/audio/audio_015.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
volatile int g_cs2b;
void CTrackAudio::Func_14DB50(const CVec4 *pos, void *x, bool flag)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(flag);
    g_cs2b = m_randA;
    g_fp();
    g_cs2b = (int)pos + (int)x + (int)flag;
}
// 0x129640: m=EAX, angle=XMM0 (forwarded to its own callee), slot/axis/flag on the stack, ret 0xC; realigns the stack.
CMatrix __stdcall Func_129640(const CMatrix *m, float angle, const CVec4 *axis, int flag)
{
    CONV_STACK(axis);
    CONV_STACK(flag);
    ALIGN_NEED();
    CMatrix r;
    g_p2a = (int)m;
    g_p2f = angle;
    g_fp();
    r.row[0] = *axis;
    r.row[1] = *axis;
    r.row[2] = *axis;
    r.row[3] = *axis;
    return r;
}

// ---- p408_phys ----
// 0x127340: box=EAX, ref=ECX, probe floats on the stack, ret 4. Writes the box, calls out.
void __stdcall PartBoxFit(SPartBoxPts *box, SPartVertRefEx *ref, const float *scale)
{
    CONV_STACK(scale);
    box->c[0].x = (float)(int)ref->verts;
    g_p2a = (int)ref;
    g_fp();
    box->c[1].x = scale[0] + scale[1];
}
// 0x40AE0 NormaliseLook (ret 4, aligned frame): used by 0x12FA40.
#include "render/water.h"
static void *volatile g_normEscape408;
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_normEscape408 = m; g_fp(); }
