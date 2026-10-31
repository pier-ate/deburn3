// Stand-ins for RenderWater (0x1AD120) and SCrashPropTable::Draw (0x1ACE00), batch p433_dbg.
#include <xtl.h>
#include "debug/entitymgr.h"
#include "render/graphicsmgr.h"
#include "render/lightvolume.h"
#include "render/water.h"
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_wFp)();
static volatile int g_wA, g_wB, g_wC, g_wD, g_wE, g_wF, g_wG;

// 0x39D60 / 0x39F60 (matched in render_009; no arguments).
void SetBlurPassStates() { g_wA = 1; g_wFp(); }
void SetTrailPassStates() { g_wB = 1; g_wFp(); }

// 0x40500: this=ESI (used twice after a call, never written), height on the stack, ret 4.
void CGraphicsManager::ReflectView(float h)
{
    CONV_STACK(h);
    g_wFp();
    g_wC = (int)this;
    g_wFp();
    g_wD = (int)this;
}

// 0x405F0 (ret 4).
void __stdcall SetViewTransforms(SWaterView *view)
{
    g_wE = (int)view;
    g_wFp();
}
PIN_FUNC(SetViewTransforms);

// 0x34F840 (reg=ECX, data=EDX): a leaf that copies four dwords into the constant cache.
static DWORD g_wConst[96 * 4];
void D3DFASTCALL D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data)
{
    DWORD *dst = &g_wConst[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}
PIN_FUNC(D3DDevice_SetVertexShaderConstant1);   // keep the real ECX/EDX fastcall (esc253, from ddc)

// 0x3A840 (stdcall, ret 0x10) and 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8).
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all)
{
    CONV_STACK(lv); CONV_STACK(count); CONV_STACK(m); CONV_STACK(all);   // esc77: all four pushed (ret 0x10)
    g_wF = (int)lv + count + (int)m + all;
    g_wFp();
}
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all)
{
    CONV_STACK(lv);
    CONV_STACK(all);
    g_wG = count;
    g_wA = (int)m;
    g_wFp();
}
