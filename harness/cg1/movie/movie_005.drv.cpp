// Harness driver for src/cg1/movie/movie_005.cpp.
#include "cg1/lightconsts.h"

struct CWaterStub { char m_pad[0x680]; CShaderLighting m_lighting; };
static void (*volatile g_fp)();

// 0x40802: `lea ecx, [esi + 0x680]; mov eax, ebx; call` at the end of the water setup.
extern "C" __declspec(dllexport) void HarnessEntry(CWaterStub *water, const CLightRig *rig)
{
    g_fp();
    rig->GetShaderLighting(&water->m_lighting);
}
