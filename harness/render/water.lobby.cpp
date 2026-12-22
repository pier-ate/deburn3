// Stand-ins for the callees of RenderLobbyCube (0x3FEE0) that the water TU does not otherwise link.
#include <xtl.h>
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/matrix.h"
#include "core/vec4.h"
#include "cg1/frustum.h"
#include "world/environment.h"

static void (*volatile g_lbFp)();
static volatile int g_lbSink, g_lbSink2, g_lbSink3;
static volatile float g_lbF;

// (h1f: D3DDevice_Clear and SetVertexShaderConstant1 come from the real d3d8ltcg.lib.)

__declspec(noinline) void BeginEffectPass() { g_lbFp(); }
__declspec(noinline) void EndEffectPass() { g_lbFp(); g_lbSink = 1; }
// 0x32580: mode in EBX.
void DrawEffectStrip(int mode)
{
    __asm { xor esi, esi }
    __asm { xor edi, edi }
    g_lbFp();
    g_lbSink = mode;
    g_lbFp();
    g_lbSink2 = mode;
    g_lbFp();
    g_lbSink3 = mode;
}

// 0x34E4E0 D3DDevice_SetScreenSpaceOffset called out of line by 0x3FA20 (stdcall, ret 8).
void __stdcall SetScreenSpaceOffsetCall(float x, float y)
{
    g_lbF = x + y;
    g_lbFp();
}
PIN_FUNC(SetScreenSpaceOffsetCall);

// 0x1ADA40 the stream's cube pass (stdcall, ret 4).
extern "C" void __stdcall Mvp_RenderStreamCube_1ADA40(void *stream)
{
    g_lbSink = (int)stream;
    g_lbFp();
}
PIN_FUNC(Mvp_RenderStreamCube_1ADA40);

// 0x188F80 SpawnFlareB (this in EAX).
void CEnvironment::SpawnFlareB() { g_lbSink = (int)this; g_lbFp(); }

// 0x1AD350 (stdcall, ret 8).
struct CMeshRenderer { char pad[0x100]; };
void __stdcall EntityMgr_DrawMeshLists(CMeshRenderer *renderer, int mode)
{
    g_lbSink = (int)renderer + mode;
    g_lbFp();
}
PIN_FUNC(EntityMgr_DrawMeshLists);

// 0x1AF280 BuildFrustumPlanes: cam=ECX, offset=EDX, out/window/near/far on the stack (caller-pop).
// esc677: the real body, from water.geometry.cpp (harness/cg1/math/geometry_real.h), instead of the esc355
// stand-in (a pinned __fastcall sink + an opaque call).
