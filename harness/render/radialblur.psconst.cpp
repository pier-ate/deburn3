// Stand-in for 0x34E9A0 D3DDevice_SetPixelShaderConstant (count in EAX, register in ECX, data on the stack, ret 4);
// the d3d8ltcg.lib copy is LTCG intermediate code that stays stdcall here, so (as in render_004.shaderconst.cpp) an LTCG stand-in gives the register convention.
#include <xtl.h>
#include "core/conv.h"

static void (*volatile g_psFp)();
static volatile int g_psSink;
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    g_psSink = count;
    g_psSink = reg;
    g_psSink = (int)data;
    g_psFp();
}
