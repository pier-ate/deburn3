// Harness driver for src/vehicle/vehicle_004.cpp.
#include "vehicle/collisionhull.h"
#include "common/conv.h"
#include "common/pin.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
#include "common/align.h"
#include "cg1/math_001.h"
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"

// g_contactScratch: defined in src/vehicle/vehicle_004.cpp (tools/datadefs.py)
static void (*volatile g_fp)();
static volatile int g_sink;

// 0x38C00: matrix, dst, src and count on the stack, caller-pop (non-LTCG-looking, called out of line).
static const void *volatile g_sinkP;
void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
    g_sinkP = m; g_sinkP = dst; g_sinkP = src; g_sinkP = (const void *)count;
    g_fp();
}
PIN_FUNC(TransformPointsSSE);


// 0xFF160 AngleBetween (a=EAX, b=ECX, result XMM0) and 0x1B2A90 ClipPolyToPlanes (dst=EAX, src=EDX, three stack arguments, aligned frame): callees of 0x10B500.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }
int ClipPolyToPlanes(CVec4 *dst, const CVec4 *src, int n, const CPlaneList *list, CVec4 *outSum)
{
    CONV_STACK(n); CONV_STACK(list); CONV_STACK(outSum);
    ALIGN_NEED();
    g_sinkP = dst; g_sinkP = src; g_sinkP = list; g_sinkP = outSum;
    dst[0] = src[0];
    g_fp();
    return g_sink;
}

CVec4 g_hullBoundsInitMax = CVec4(_mm_set1_ps(-1000.0f));    // 0x0040A740
CVec4 g_hullBoundsInitMin = CVec4(_mm_set1_ps(1000.0f));     // 0x0040A750
CVec4 g_clipBuf[2][0x78];               // 0x005A53C0
void *volatile harness_escape_p170[] = { g_clipBuf };

extern "C" __declspec(dllexport) void HarnessEntry(const CVec4 *pts, int n, CVec4 *out, CVec4 *mn, CVec4 *mx,
                                                   CHull *hull, int *cnt, CCollisionPair *pair,
                                                   CCollisionBody *a, CCollisionBody *b, bool flag)
{
    g_sink = GenerateContacts(pair);
    HullPointsCentre(pts, n, out);
    HullPointsBounds(pts, n, out, mn, mx);
    HullEdgesOnPositiveSide(mn, cnt, out, hull, pts);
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
