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

// 0x34F840 (ECX, EDX): the real one is hand-written assembly that copies the four dwords into the push
// buffer and the constant cache; it changes EAX/ECX (EBX is saved, EDX untouched).
// f13c (Render_Begin 0x38D10 174 -> MATCH): what its callers show of it is
//   (1) the data pointer is KEPT (g_r9P): a caller's argument local never shares a stack slot with another
//       local (frame 0x64; with a read-only leaf the operator- temporary shared lightB's slot, 0x54);
//   (2) it writes no memory the caller reads: only DIRECT global stores here. With indexed stores through a
//       computed pointer (`dst = &cache[reg * 4]; dst[0] = ..`) or any __asm in the body the caller reloads
//       the RenderWare dirty-list count after the call; the game keeps it in ESI across the call;
//   (3) EAX and ECX are written (`reg << 4`, the copies through EAX): without that the caller keeps the
//       count in EAX across the call instead of ESI.
static DWORD g_r9Const[192 * 4];
static int g_r9T;
static const void *g_r9P;
void D3DFASTCALL D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data)
{
    g_r9T = reg << 4;
    g_r9P = data;
    g_r9Const[0] = ((const DWORD *)data)[0];
    g_r9Const[1] = ((const DWORD *)data)[1];
    g_r9Const[2] = ((const DWORD *)data)[2];
    g_r9Const[3] = ((const DWORD *)data)[3];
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
