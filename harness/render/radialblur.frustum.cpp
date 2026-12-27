// Stand-in for SphereInFrustum 0x1B06E0 (sphere=EAX, frustum=ESI), callee of PrepareTrafficView 0x314F0 (p425_net).
#include "core/conv.h"
#include "core/vec4.h"
#include "cg1/intersection.h"
#include "common/align.h"

static void (*volatile g_fpF)();
static volatile int g_sF;

int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    ALIGN_NEED();
    g_sF = (int)sphere->x;
    g_fpF();
    g_sF = ((const int *)frustum)[0] + ((const int *)frustum)[1];
    return g_sF + ((const int *)frustum)[2];
}
