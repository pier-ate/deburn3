// esc333: D3DDevice_SetVertexShaderConstant1 (0x34F840) and ...Constant4 (0x34F8F0) were undefined under
// /FORCE:UNRESOLVED, so both landed at one address (tools/foldaudit.py FOLD/CALL/unres). Leaves like the real
// d3d8ltcg.lib bodies (reg in ECX, data in EDX), copied from harness/render/render_009.d3d.cpp.
#include <xtl.h>

static DWORD g_r14Const[96 * 4];
void D3DFASTCALL D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data)
{
    DWORD *dst = &g_r14Const[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data)
{
    DWORD *dst = &g_r14Const[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    for (int i = 0; i < 16; i++)
        dst[i] = src[i];
}
