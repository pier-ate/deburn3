// Stand-ins for src/cg1/math/math_001.cpp's callees outside the TU (p292_cg1: 0x1AF980 Query).
#include "cg1/math_001.h"
#include "camera/cameratuning.h"
#include "core/maths.h"
#include "common/conv.h"
#include "common/align.h"

static void (*volatile g_fp)();
static volatile int g_kdS;

// 0x1B1370 (mesh=ECX, seg and out on the stack, caller-pop).
int CastSegmentFloatMeshNearest(const SFloatMesh *mesh, const CMoveSegment *seg, SMeshHit *out)
{
    CONV_STACK(seg);
    CONV_STACK(out);
    g_kdS = g_kdS << (int)mesh;
    g_fp();
    return g_kdS;
}

// 0x162350 (src/camera/cameratuning.cpp, matching): copy of the real body.
CVec4 RecipExtent(const CVec4 *ab)
{
    CVec4 d = Vec4Sub(ab[1], ab[0]);
    CVec4 r;
    if (Abs(d.x) <= 1.52588e-05f) r.x = 3.402823466e+38f; else r.x = 1.0f / d.x;
    if (Abs(d.y) <= 1.52588e-05f) r.y = 3.402823466e+38f; else r.y = 1.0f / d.y;
    if (Abs(d.z) <= 1.52588e-05f) r.z = 3.402823466e+38f; else r.z = 1.0f / d.z;
    return r;
}

// 0x1B2940 (sphere=EAX, mesh/cb/user on the stack, caller-pop, aligned frame; p316_cg1).
int WalkQuantMeshSphere(const CVec4 *sphere, const SQuantMesh *mesh, PFN_MeshHit cb, void *user)
{
    ALIGN_NEED();
    CONV_STACK(mesh);
    CONV_STACK(cb);
    CONV_STACK(user);
    g_kdS = (int)sphere->x;
    g_fp();
    return g_kdS;
}
