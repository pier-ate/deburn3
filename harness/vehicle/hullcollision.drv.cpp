// Harness driver for src/vehicle/hullcollision.cpp.
#include "vehicle/collisionhull.h"
#include "common/conv.h"
#include "common/pin.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
#include "common/align.h"
#include "cg1/intersection.h"
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"

// g_contactScratch: defined in src/vehicle/hullcollision.cpp (tools/datadefs.py)
static void (*volatile g_fp)();
static volatile int g_sink;

// 0x38C00: matrix, dst, src and count on the stack, caller-pop. i5v: the real body (src/render/trailend.cpp). The stand-in
// that was here stored its pointers and called out: CollideHulls 0x10AC20 then scored 115 here and 213 in the whole-program
// link; with this body it is 213 here too. i7v: `extern inline` (COMDAT): CollideHulls reloads its spilled count across the
// call, as callers of a COMDAT do (213 -> 115). trailend.cpp needs the same for the whole-program link.
extern inline __declspec(noinline) void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
}
PIN_FUNC(TransformPointsSSE);


// 0xFF160 AngleBetween (a=EAX, b=ECX, result XMM0) and 0x1B2A90 ClipPolyToPlanes (dst=EAX, src=EDX, three stack arguments, aligned frame): callees of 0x10B500.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }
// ClipPolyToPlanes: the real body in hullcollision.clip.cpp (esc463).

CVec4 g_hullBoundsInitMax = CVec4(_mm_set1_ps(-1000.0f));    // 0x0040A740
CVec4 g_hullBoundsInitMin = CVec4(_mm_set1_ps(1000.0f));     // 0x0040A750
extern CVec4 g_clipBuf[][0x78];               // 0x005A53C0
void *volatile harness_escape_p170[] = { g_clipBuf };

extern "C" __declspec(dllexport) void HarnessEntry(const CVec4 *pts, int n, CVec4 *out, CVec4 *mn, CVec4 *mx,
                                                   CHull *hull, int *cnt, CCollisionPair *pair,
                                                   CCollisionBody *a, CCollisionBody *b, bool flag)
{
    g_sink = GenerateContacts(pair);
    HullPointsCentre(out, pts, n);
    HullPointsBounds(out, mn, mx, pts, n);
    HullEdgesOnPositiveSide(cnt, mn, out, hull, pts);
    *cnt = FindClosestPlane(hull->planes, mn, hull->numPlanes);
    // 0x112230: push 0; push ecx(pair); mov ecx, esi; mov edx, ebx
    g_sink = SetupPair(pair, flag, a, b);
    // 0x109F4D: mov ecx, esi; lea eax, [esp+0x40]
    SetupPairFromBody(pair, a);
    g_sink = ClipSegmentsByPlane(out, pts, mn, n);
    g_sink = (int)ClipRayToHull(cnt, mx, hull, mn);
    g_sink = ClipSegmentsToPlanes(pts, n, out, mn, (unsigned int)*cnt);
    g_sink = (int)ClipRayToPlanes(cnt, mn, mx, hull->numPlanes, hull->planes);
}
