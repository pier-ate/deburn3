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

// 0x34C2E0 D3DDevice_Clear (ret 0x18, everything pushed).
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_lbSink = (int)rects + count + flags + color + stencil + (int)z;
    g_lbFp();
}
PIN_FUNC(D3DDevice_Clear);

// 0x34F840 (register in ECX, data in EDX; LTCG): a leaf that copies four dwords.
static DWORD g_lbConst[96 * 4];
void D3DFASTCALL D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data)
{
    DWORD *dst = &g_lbConst[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}
PIN_FUNC(D3DDevice_SetVertexShaderConstant1);   // esc355: keeps __fastcall (ECX/EDX); LTCG had made it EAX/ECX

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

// 0x1AF280 BuildFrustumPlanes: cam=ECX, window=EDX, out/offset/near/far on the stack (caller-pop).
// esc355: race_001's esc314 form, a pinned __fastcall sink homes cam=ECX, window=EDX (was EAX/ECX).
static void __fastcall BuildFrustumPlanesRegs(const CMatrix *cam, const CVec2 *window)
{
    g_lbF = 0.0f - window->x;
    g_lbF = cam->row[0].x;
}
void *volatile harness_pin_BuildFrustumPlanesRegs = (void *)&BuildFrustumPlanesRegs;
void BuildFrustumPlanes(CFrustumPlanes *out, const CMatrix &cam, const CVec2 &window, const CVec2 &off,
                        float nearDist, float farDist)
{
    CONV_STACK(out);
    CONV_STACK_ASM(off);
    ALIGN_NEED();
    BuildFrustumPlanesRegs(&cam, &window);
    g_lbFp();
    out->m_far.x = nearDist;
    out->m_far.y = farDist;
    out->m_near.x = off.x;
    out->m_near.y = off.y;
}
