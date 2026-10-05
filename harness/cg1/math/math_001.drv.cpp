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

static volatile float g_fsink3, g_fsink4;
static volatile int g_isink;
static const void *volatile g_esc;


// 0x1B1050 TriangleBoxTest: b=ECX, a=EDX, box=EDI, c and out on the stack (caller-pop); writes the normal.
static volatile int g_tbS[4];
static __declspec(noinline) void __fastcall TbSink(int a, int b) { g_tbS[0] = a; g_tbS[1] = b; }
void *volatile g_tbPin[] = { (void *)&TbSink };
bool TriangleBoxTest(const CVec4 *b, const CVec4 *a, const CAabb *box, const CVec4 *c, CVec4 *out)
{
    CONV_STACK(c);
    CONV_STACK(out);
    TbSink((int)b, (int)a);
    int k = g_tbS[1];
    g_fp();
    g_tbS[2] = (int)c + k;
    out->v = box->a.v;
    g_tbS[3] = (int)box->b.x + k;
    g_tbS[1] = k;
    return g_tbS[3] != 0;
}
static bool MeshCbA(const SMeshHit *h, void *user) { g_isink = (int)h + (int)user; return g_isink != 0; }
static PFN_MeshHit volatile g_meshCb = MeshCbA;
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
    case 14: g_sink = WalkMeshBox((const SFloatMesh *)tri, aabb, g_meshCb, out); break;
    case 15: g_sink = CastSegmentMesh((const CMoveSegment *)tri, (const SQuantMesh *)&tri[2], g_meshCb, out); break;
    case 16: g_sink = CastSegmentMeshNearest((const SQuantMesh *)&tri[2], (const CMoveSegment *)tri, (SMeshHit *)out); break;
    case 17: g_sink = SphereBoxClass((const CAabb *)&tri[0], &out[0]); break;
    case 6: g_sink = SphereTouchesBox(aabb, &tri[0]); break;
    }
}
