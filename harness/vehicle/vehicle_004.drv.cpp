// Harness driver for src/vehicle/vehicle_004.cpp.
#include "vehicle/collisionhull.h"
#include "common/conv.h"
#include "common/pin.h"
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

// 0x10B500: pair and scratch on the stack, caller-pop.
void BuildContactManifold(CCollisionPair *pair, CVec4 *scratch)
{
    CONV_STACK(pair); CONV_STACK(scratch);
    g_sink = (int)pair + (int)scratch;
    g_fp();
}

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
    g_sink = ClipSegmentsByPlane(mn, n, out, pts);
    g_sink = (int)ClipRayToHull(cnt, mx, hull, mn);
    g_sink = ClipSegmentsToPlanes(pts, n, out, mn, (unsigned int)*cnt);
    g_sink = (int)ClipRayToPlanes(cnt, mx, mn, hull->numPlanes, hull->planes);
}
