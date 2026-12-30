// Stand-ins for physics/partdamage's callees outside the batch.
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
extern const float g_k3A69C4 = 0.1f;   // .rdata object (core/rdataconst.h), read by the callees.cpp stand-in
#include "../audio/trackaudio.callees.cpp"    // PlayGlassFront, PlayLargePartDeform (matching conventions)

// 0x14D5F0 (defined in src/audio/trackaudio.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
void CTrackAudio::PlayGlassFront(const CVec4 *pos, float t, bool zero)
{
    CONV_STACK(pos); CONV_STACK(t); CONV_STACK(zero);
    g_cs1 = m_randA;
    g_fp();
    g_cs1 = (int)pos + (int)t + (int)zero;
}

// 0x14EB00 (defined in src/audio/trackaudio.cpp, not linked here): this=EAX, pos=EDX, t=XMM0.
void CTrackAudio::PlayLargePartDeform(const CVec4 *pos, float t)
{
    g_csf = t * 2.0f;
    g_cs4 = m_randA;
    EdxSink(m_randB, pos);
    g_fp();
}

volatile int g_p2a, g_p2b, g_p2sh;
volatile float g_p2f;

// 0x14ECB0 CTrackAudio::PlaySmallPartDeform: this=EAX, pos=EBX (direct, never written), t=XMM0, caller-pop.
// pos only gets EBX if no caller up the chain has an aligned frame (see the driver's CallPartPos).
void CTrackAudio::PlaySmallPartDeform(const CVec4 *pos, float t)
{
    g_csf = t * 5.0f;
    g_p2a = m_randA;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_p2a += i + j; }
    g_csf = pos->x + pos->y;
}

// ---- p35_phys ----
// 0x12C3F0: the real body is in src/physics/partdamage.cpp (round M6).
// ---- p47_hot ----
// 0x12A210: the real body is in src/physics/partdamage.cpp (p363_phys).

// ---- p74_phys ----
#include "common/align.h"
// 0x12E4D0: this=EAX, no stack arguments; realigns the stack.
#if 0   // p569: harness-visible draft in src/physics/partdamage.cpp
void SCarPartFx::WorkInHit()
{
    ALIGN_NEED();
    g_p2a = (int)def;
    g_fp();
    g_p2b = (int)damage;
}
#endif

// ---- p215_phys ----
#include "vehicle/crashdirector.h"
// 0x10C3B0: a=EAX, b=ECX, axis on the stack; realigns the stack.
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis)
{
    CONV_STACK(axis);
    ALIGN_NEED();
    // esc372: a read-only body (the game's reads only) cost 0x129D00 37 -> 95 and four MATCHes; kept the opaque form.
    g_p2f = a->x + b->x;
    g_fp();
    return axis->x + g_p2f;
}

// ---- p287_phys ----
// 0xBFB50 LookBasis (dir=EAX, up=ECX, hidden return slot in EBX; an 8-aligned frame).
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}

// 0x121C00 MakeBasis (a=EAX, b=ECX, hidden return slot in EBX; defined in src/traffic/carbody.cpp, not
// linked here): the callee of the part skin blend 0x12B390.
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b)
{
    // h16a: the real body (keep in step with src/traffic/carbody.cpp); the old opaque one stored both
    // argument pointers, so the caller's vectors escaped: 0x12B390 389 -> 372.
    CMatrix m;
    m.row[0].v = a.v;
    m.row[1].v = b.v;
    __m128 a1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(m.row[1].v, m.row[1].v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[2].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[2].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}

// ---- p323_phys ----
// 0x14D8A0 (defined in src/audio/trackaudio.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
void CTrackAudio::PlayGlassSides(const CVec4 *pos, void *x, bool zero)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(zero);
    g_cs2 = m_randB;
    g_fp();
    g_cs2 = (int)pos + (int)x + (int)zero;
}
// ---- p342_phys ----
// 0x14DB50 (defined in src/audio/trackaudio.cpp, not linked here): this=EAX, three stack dwords, ret 0xC.
volatile int g_cs2b;
void CTrackAudio::PlayGlassWindscreen(const CVec4 *pos, void *x, bool flag)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(flag);
    g_cs2b = m_randA;
    g_fp();
    g_cs2b = (int)pos + (int)x + (int)flag;
}
// 0x129640: the real body is in src/physics/partdamage.cpp (round M6).

// ---- p408_phys ----
// 0x127340 PartBoxFit: the real body is in src/physics/partdamage.cpp (p568).
// 0x40AE0 InvertRigid (ret 4, aligned frame): used by 0x12FA40.
#include "render/viewrender.h"
// f42g: the real body (src/render/viewrender.cpp, an `extern inline` COMDAT with hand asm), not a stand-in that
// keeps the pointer (ptrescape ESCAPES-OURS): the game's callee only reads and writes through m.
extern inline void __stdcall InvertRigid(CMatrix *m)
{
    CMatrix t = *m;
    __asm {
        mov     esi, m
        lea     edi, t
        mov     eax, [edi + 0x10]
        mov     ecx, [edi + 0x20]
        mov     [esi + 4], eax
        mov     [esi + 8], ecx
        mov     eax, [edi + 4]
        mov     ecx, [edi + 0x24]
        mov     [esi + 0x10], eax
        mov     [esi + 0x18], ecx
        mov     eax, [edi + 8]
        mov     ecx, [edi + 0x18]
        mov     [esi + 0x20], eax
        mov     [esi + 0x24], ecx
        movss   xmm0, [esi + 0x30]
        movss   xmm1, [esi + 0x34]
        movss   xmm2, [esi + 0x38]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, [esi]
        mulps   xmm1, [esi + 0x10]
        mulps   xmm2, [esi + 0x20]
        addps   xmm0, xmm1
        addps   xmm0, xmm2
        movaps  [esi + 0x30], xmm0
    }
    m->row[3] = -m->row[3];
}
void (__stdcall *volatile g_normLookRef408)(CMatrix *) = &InvertRigid;   // keeps the COMDAT out of line
