// d3d stand-ins removed: real d3d8ltcg.lib linked (HARNESS-LINK in render_009.drv.cpp).
// p257: with constant arguments (0x39140: SetStreamSource(0, NULL, 0)) the real lib's body gets
// inlined, while the game calls it out of line (stdcall, ret 0xC); same for Release (ret 4).
// Opaque stand-ins keep these two calls out of line.
#include <xtl.h>
#include "common/pin.h"

static void (*volatile g_r9Fp)();
static volatile int g_r9Sink;

void WINAPI D3DDevice_SetStreamSource(UINT n, D3DVertexBuffer *vb, UINT stride)     // 0x34EDB0
{
    g_r9Sink = n + (int)vb + stride;
    g_r9Fp();
}
PIN_FUNC(D3DDevice_SetStreamSource);

ULONG WINAPI D3DResource_Release(D3DResource *res)                                  // 0x34C8A0
{
    g_r9Sink = (int)res;
    g_r9Fp();
    return g_r9Sink;
}
PIN_FUNC(D3DResource_Release);

// A leaf like the real one: it copies the four dwords into the constant cache and changes only
// EAX/ECX (EBX is saved, EDX untouched).
static DWORD g_r9Const[96 * 4];
void D3DFASTCALL D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data)       // 0x34F840 (ECX, EDX)
{
    DWORD *dst = &g_r9Const[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

// 0x34F8F0 (ECX, EDX): four constant registers from a 4x4 block, a leaf like Constant1.
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data)
{
    DWORD *dst = &g_r9Const[(reg & 0x7F) * 4];
    const DWORD *src = (const DWORD *)data;
    for (int i = 0; i < 16; i++)
        dst[i] = src[i];
}
PIN_FUNC(D3DDevice_SetVertexShaderConstant4);   // esc355: keeps __fastcall (ECX/EDX); LTCG had made it EAX/ECX
