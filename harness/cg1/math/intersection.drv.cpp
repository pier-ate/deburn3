// Harness driver for src/cg1/math/intersection.cpp.
extern const float g_k3A2808 = 500.0f;  // 0x003A2808 (rdataconst.h)
#include "cg1/intersection.h"
#include "cg1/spheretree.h"
#include "camera/cameratuning.h"
#include "score/scoregate.h"
#include "world/trafficaxle.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include <new>

static void (*volatile g_fp)();
static int g_sink;
#include "core/vec4init.h"
extern CVec4F g_zeroVec4;                      // 0x4A4240 (zero in .data)
void *volatile g_escZero[] = { &g_zeroVec4 };
typedef void (CBoxCorners::*PFN_Build)(const CBoxBasis *);
PIN_METHOD(CBoxCorners, Build, PFN_Build);
static volatile float g_fsink, g_fsink2;

static volatile float g_fsink3, g_fsink4;
static volatile int g_isink;
struct CCollMesh { int Query(const void *a, void *b); };   // 0x1AF980 (this=EDI)
static const void *volatile g_esc;


// 0x1B1050 TriangleSphereTest is defined in src.
static bool MeshCbA(const SMeshHit *h, void *user) { g_isink = (int)h + (int)user; return g_isink != 0; }
static PFN_MeshHit volatile g_meshCb = MeshCbA;
void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);   // 0x1AFF70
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
    case 3: g_sink = ClipTriangleAabb(out, tri, aabb); break;
    case 4: g_sink = FrustumTest(out, tri); break;
    case 5: g_sink = SphereClassify(out[1], out[0]); break;
    case 7: out[0] = DequantVertex(g_sink, (const SQuantMesh *)tri); break;
    case 8: g_sink = SlabClip(&out[0].x, &out[1].x, tri[0].x, tri[1].x, tri[2].x, tri[3].x); break;
    case 9: g_sink = ClipPolyToPlanes(tri, out, 3, planes, &out[1]); break;
    case 10: g_sink = SphereInFrustum(&tri[0], (const CFrustumPlanes *)planes); break;
    case 11: g_sink = SegmentHitsSphere((const CMoveSegment *)tri, &out[0]); break;
    case 12: g_sink = SphereTest((SSphereNode *)&tri[0], &out[0], (SSphereHit *)&out[1]); break;
    case 13: g_sink = IntersectSegmentTriangle(&tri[0], &tri[3], &tri[4], &tri[5], &out[0].x, &out[1].x, &out[2].x); break;
    case 14: g_sink = WalkMeshSphere((const SFloatMesh *)tri, aabb, g_meshCb, out); break;
    case 15: g_sink = CastSegmentMesh((const CMoveSegment *)tri, (const SQuantMesh *)&tri[2], g_meshCb, out); break;
    case 16: g_sink = CastSegmentMeshNearest((const CMoveSegment *)tri, (const SQuantMesh *)&tri[2], (SMeshHit *)out); break;
    case 17: g_sink = SphereBoxClass(&out[0], (const CAabb *)&tri[0]); break;
    case 18: g_sink = ((CCollMesh *)hdr)->Query(tri, out); break;
    case 19: WalkMesh((int)hdr, (void *)&tri[0], (void *)g_meshCb, out); break;
    case 20: g_sink = CastSegmentFloatMesh((const CMoveSegment *)&tri[2], (const SFloatMesh *)tri, g_meshCb, out); break;
    case 6: g_sink = SphereTouchesBox(aabb, &tri[0]); break;
    case 21: ((CShotTree *)hdr)->Cast(tri, (bool (*)(CShotPick *, float *))g_meshCb, &out[0].x); break;   // 0x1AFC90: this=EDI, 0x162A90 PlaceAt
    }
}
