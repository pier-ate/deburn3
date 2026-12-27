// Callee stand-ins for DrawScreenBlur2 0x474D0 (render/zoomblur).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"
#include "render/water.h"

static void (*volatile g_blurFp)();
static volatile int g_blurSink;

// 0x34E9A0 D3DDevice_SetPixelShaderConstant (count in EAX, register in ECX, data on the stack, ret 4);
// same shape as harness/render/radialblur.psconst.cpp.
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    g_blurSink = count;
    g_blurSink = reg;
    g_blurSink = (int)data;
    g_blurFp();
}

// 0x1D7D50 RW draw (cdecl, outside LTCG)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_blurSink = mode + b + a + size;
    g_blurFp();
}
PIN_FUNC(RwXbDrawWithState);

// 0x402C0 (stdcall, ret 4)
void __stdcall RestoreBackBuffer(CGraphicsManager *gm)
{
    CONV_STACK(gm);                     // esc355: was EAX (standinaudit DIFF:regs); the game reads [esp+4]
    g_blurSink = (int)gm;
    g_blurFp();
}

// 0x41270
void SetPlainTexturedPassStates()
{
    g_blurFp();
}
