// Harness driver for src/vehicle/vehicle_004.cpp.
#include "vehicle/collisionhull.h"
#include "common/conv.h"

// g_contactScratch: defined in src/vehicle/vehicle_004.cpp (tools/datadefs.py)
static void (*volatile g_fp)();
static volatile int g_sink;

// 0x10AC20: pair on the stack, caller-pop.
bool CollideHulls(CCollisionPair *pair)
{
    CONV_STACK(pair);
    g_sink = (int)pair;
    g_fp();
    return g_sink != 0;
}

// 0x10B500: pair and scratch on the stack, caller-pop.
void BuildContactManifold(CCollisionPair *pair, CVec4 *scratch)
{
    CONV_STACK(pair); CONV_STACK(scratch);
    g_sink = (int)pair + (int)scratch;
    g_fp();
}

bool CollideHulls(CCollisionPair *pair);

CVec4 g_clipBuf[2][0x78];               // 0x005A53C0
void *volatile harness_escape_p170[] = { g_clipBuf };

extern "C" __declspec(dllexport) void HarnessEntry(const CVec4 *pts, int n, CVec4 *out, CVec4 *mn, CVec4 *mx,
                                                   CHull *hull, int *cnt, CCollisionPair *pair,
                                                   CCollisionBody *a, CCollisionBody *b, bool flag)
{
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
