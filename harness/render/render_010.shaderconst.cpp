// Callees of CLightVolume::DrawInstances (0x3A840) that the game reaches through d3d8ltcg.lib's custom
// conventions: 0x34F8F0 SetVertexShaderConstant4 (reg in ECX, data in EDX) and 0x34E9A0
// SetPixelShaderConstant (count in EAX, register in ECX, data on the stack, ret 4).
#include <xtl.h>
#include <mmintrin.h>
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_scFp)();
static volatile int g_scSink;
static void __fastcall ConstSink4(int a, const void *b) { g_scSink = a + (int)b; }
PIN_FUNC(ConstSink4);
static unsigned g_scCache[128 * 4];
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data)
{
    // w32d: the game's body (0x34F8F0) is a leaf: it reads the 16 dwords, writes the push buffer and the constant
    // cache and touches no XMM register (an opaque call here made the callers reload every XMM value after it)
    const __m64 *src = (const __m64 *)data;
    __m64 *dst = (__m64 *)&g_scCache[(reg & 0x7F) * 4];
    __m64 a0 = src[0], a1 = src[1], a2 = src[2], a3 = src[3], a4 = src[4], a5 = src[5], a6 = src[6], a7 = src[7];
    dst[0] = a0;
    dst[1] = a1;
    dst[2] = a2;
    dst[3] = a3;
    dst[4] = a4;
    dst[5] = a5;
    dst[6] = a6;
    dst[7] = a7;
    _mm_empty();
}
PIN_FUNC(D3DDevice_SetVertexShaderConstant4);
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    ALIGN_NEED();           // 0x34E9A0 holds an 8-aligned frame
    g_scSink = count;
    g_scSink = reg;
    g_scSink = (int)data;
    g_scFp();
}
