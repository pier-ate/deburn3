// Callees of DrawEffectStrip (0x32580) that the game reaches through d3d8ltcg.lib's custom conventions:
// 0x34F8F0 SetVertexShaderConstant4 (reg in ECX, data in EDX) and 0x34E9A0 SetPixelShaderConstant (count in
// EAX, register in ECX, data on the stack, ret 4).
// XGMatrixMultiply (0x1CF153) comes from the real xgraphicsltcg.lib.
// XGMatrixTranspose is the real xgraphicsltcg.lib (inlined by LTCG).
#include <xtl.h>
#include <xgmath.h>
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_scFp)();
static volatile int g_scSink;
static void __fastcall ConstSink4(int a, const void *b) { g_scSink = a + (int)b; }
PIN_FUNC(ConstSink4);
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data)
{
    ConstSink4(reg, data);
    g_scFp();
}
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    g_scSink = count;
    g_scSink = reg;
    g_scSink = (int)data;
    g_scFp();
}
