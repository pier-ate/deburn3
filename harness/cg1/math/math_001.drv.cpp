// Harness driver for src/cg1/math/math_001.cpp.
#include "cg1/math_001.h"
#include "cg1/spheretree.h"
#include "score/scoregate.h"
#include "world/trafficaxle.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include <new>

static void (*volatile g_fp)();
static int g_sink;
CVec4 g_zeroVec4;                       // 0x4A4240 (zero in .data)
void *volatile g_escZero[] = { &g_zeroVec4 };
typedef void (CBoxCorners::*PFN_Build)(const CBoxBasis *);
PIN_METHOD(CBoxCorners, Build, PFN_Build);
static volatile float g_fsink, g_fsink2;

// 0x1B09C0: lo=XMM6, hi=XMM7, the rest on the stack, caller-pop. The game's leaf body allocates
// its temporaries first, leaving the bounds XMM6/XMM7; XmmBusy6() reproduces that (esc3).
static volatile float g_fsink3, g_fsink4;
static volatile int g_isink;
int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int n, int axis, float lo, float hi)
{
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(n);
    CONV_STACK(axis);
    g_fsink = lo;
    g_fsink2 = hi;
    XmmBusy6();
    g_fsink3 = lo;
    g_fsink4 = hi;
    g_isink = (int)dst + (int)src + n + axis;
    g_fp();
    return g_isink;
}

// 0x1B0C80: plane=EAX, n=ECX, src and dst on the stack; the game's body holds an aligned frame.
static const void *volatile g_esc;
int ClipPolyPlane(const CVec4 *plane, int n, const CVec4 *src, CVec4 *dst)
{
    CONV_STACK(src);
    CONV_STACK(dst);
    ALIGN_NEED();
    g_esc = plane;
    g_isink <<= n;                      // n = ECX (shift count)
    g_esc = src;
    g_esc = dst;
    g_fp();
    return g_isink;
}

// 0x11AD90 / 0x1AD063: callers have aligned frames.
extern "C" __declspec(dllexport) void HarnessEntry(int which, CBoxCorners *corners, const CBoxBasis *box,
                                                   CVec4 *out, const CVec4 *tri, CFixupHeader *hdr, const CAabb *aabb, const CPlaneList *planes)
{
    CVec4 aligned;
    out[15] = aligned;
    switch (which) {
    case 0: corners->Build(box); break;
    case 1: out[0] = TriangleNormal(&tri[0], &tri[1], &tri[2]); break;
    case 2: hdr->Fixup(); break;
    case 3: g_sink = ClipTriangleToBox(tri, out, aabb); break;
    case 4: g_sink = FrustumTest(out, tri); break;
    case 5: g_sink = SphereClassify(out[0], out[1]); break;
    case 7: out[0] = DequantVertex(g_sink, (const SQuantMesh *)tri); break;
    case 8: g_sink = SlabClip(&out[0].x, &out[1].x, tri[0].x, tri[1].x, tri[2].x, tri[3].x); break;
    case 9: g_sink = ClipPolyToPlanes(out, tri, 3, planes, &out[1]); break;
    case 10: g_sink = SphereInFrustum(&tri[0], (const CFrustumPlanes *)planes); break;
    case 11: g_sink = SegmentHitsSphere((const CMoveSegment *)tri, &out[0]); break;
    case 12: g_sink = SphereTest((SSphereNode *)&tri[0], &out[0], (SSphereHit *)&out[1]); break;
    case 13: g_sink = IntersectSegmentTriangle(&tri[0], &tri[3], &tri[4], &tri[5], &out[0].x, &out[1].x, &out[2].x); break;
    case 6: g_sink = SphereTouchesBox(aabb, &tri[0]); break;
    }
}
