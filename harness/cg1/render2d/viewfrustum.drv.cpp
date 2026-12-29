// Harness driver for src/cg1/render2d/viewfrustum.cpp.
#include "cg1/viewfrustum.h"

struct CWaterStub { char m_pad[0x680]; CFrustumPlanes m_viewFrustum; };
static void (*volatile g_fp)();

// 0x40802: `lea ecx, [esi + 0x680]; mov eax, ebx; call` at the end of the water setup.
extern "C" __declspec(dllexport) void HarnessEntry(CWaterStub *water, const CCameraPlanes *camera)
{
    g_fp();
    camera->GetFrustumPlanes(&water->m_viewFrustum);
}
