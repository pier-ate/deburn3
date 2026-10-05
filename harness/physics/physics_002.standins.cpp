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

// 0x12A8B0: this=ESI, five stack dwords, ret 0x14.
void CPartFx::Func_12A8B0(int a, int b, int c, int d, float e)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e);
    g_p2b = a + b;
    g_fp();
    g_p2f = e + (float)c + d;
    m_matrix = 0;
    g_fp();
    m_pose = 0;
}

// ---- p35_phys ----
CVec4 g_p35v;
// 0x129770: this=ECX, no stack arguments, returns bool.
bool CPartDyn::Func_129770()
{
    g_p2a = 1 << (int)this;
    g_p2b = (int)m_model;
    g_fp();
    return g_p2b != 0;
}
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
// 0x129D00: this=EAX, type and duration on the stack (ret 8), intensity in XMM1.
void CPartFx::Func_129D00(int type, float duration, float intensity)
{
    CONV_STACK(type);
    CONV_STACK(duration);
    g_p2a = (int)m_matrix;
    g_p2f = intensity;
    XmmBusy1();
    g_p2f = intensity + duration;
    g_p2b = type;
    g_fp();
}
// 0x12A210: this=EAX, three stack dwords (ret 0xC).
void CPartFx::Func_12A210(float intensity, float duration, int flag)
{
    CONV_STACK(intensity);
    CONV_STACK(duration);
    CONV_STACK(flag);
    g_p2a = (int)m_matrix;
    g_p2f = intensity + duration;
    g_p2b = flag;
    g_fp();
    m_pose = 0;
}

// ---- p72_phys ----
// 0x129040: part=EAX, m=ECX, this on the stack, ret 4; realigns the stack.
void CPartFx::SetPartMatrix(int part, const CMatrix *m)
{
    CONV_STACK_THIS();
    g_p2a = part;
    g_p2b = 1 << (int)m;
    CVec4 loc;
    loc = m->row[3];
    g_p35v = loc;
    g_fp();
    m_pose = (SPartPose *)g_p2b;
}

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

static void __fastcall FSinkTri(int a, int b) { g_p2a = a; g_p2b = b; }
static void (__fastcall *volatile g_fsinkTri)(int, int) = FSinkTri;
// 0x130700: n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack, caller-pop; returns bool; realigns the stack.
bool TriProject(const CVec4 *v1, const CVec4 *v2, const CVec4 *n, CVec4 *out, const CVec4 *p, const CVec4 *v0, float maxSq)
{
    CONV_STACK(p); CONV_STACK(v0); CONV_STACK(maxSq);
    ALIGN_NEED();
    g_p2f = n->x + v0->x;
    g_fsinkTri(g_p2sh, (int)v2);
    g_fp();
    out->x = v1->x;
    out->y = v1->y + g_p2f;
    return v1->z > 0.0f;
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
