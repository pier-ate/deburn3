// Harness driver for src/cg1/math/geometry.cpp.
#include "cg1/frustum.h"

static void (*volatile g_fp)();
float g_sink;

// 0x3FC28 / 0x400CC: matrix in ESI -> ECX, window and offset are stack locals, near 0.1, far 200.
extern "C" __declspec(dllexport) void HarnessEntry(const CMatrix *cam, CFrustumPlanes *out)
{
    CVec2 window(1.0f, 0.75f);
    CVec2 offset(0.0f, 0.0f);
    g_fp();
    BuildFrustumPlanes(out, *cam, window, offset, 0.1f, 200.0f);
    g_sink = out->m_d[0];
}
