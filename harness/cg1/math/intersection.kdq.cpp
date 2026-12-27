// Stand-ins for src/cg1/math/intersection.cpp's callees outside the TU (p292_cg1: 0x1AF980 Query).
#include "cg1/intersection.h"
#include "camera/cameratuning.h"
#include "core/maths.h"
#include "common/conv.h"
#include "common/align.h"

static void (*volatile g_fp)();
static volatile int g_kdS;

// 0x162350 (src/camera/cameratuning.cpp, matching): copy of the real body.
// t3x: `inline`, so callers take every XMM register as written: the game keeps no 0.0 over the call (0x1AFC90).
extern inline __declspec(noinline) CVec4 CMoveSegment::RecipExtent() const
{
    CVec4 d = Vec4Sub(to, from);
    CVec4 r;
    if (Abs(d.x) <= 1.52588e-05f) r.x = 3.402823466e+38f; else r.x = 1.0f / d.x;
    if (Abs(d.y) <= 1.52588e-05f) r.y = 3.402823466e+38f; else r.y = 1.0f / d.y;
    if (Abs(d.z) <= 1.52588e-05f) r.z = 3.402823466e+38f; else r.z = 1.0f / d.z;
    return r;
}

// 0x1B2940 WalkQuantMeshSphere: the real body is in src (match_m1).
