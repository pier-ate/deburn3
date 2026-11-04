// Stand-ins for FeViewPassA 0x41480 (src/render/water.cpp): the shader-constant setter and the RwXb draw.
#include <xtl.h>
#include "core/conv.h"

static void (*volatile g_blurFp)();
static volatile int g_blurSink;
static const void *volatile g_blurEscape;

// 0x34E9A0 D3DDevice_SetPixelShaderConstant: count in EAX, register in ECX, data on the stack, ret 4.
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    g_blurSink = count;
    g_blurSink = reg;
    g_blurSink = (int)data;
    g_blurFp();
}

// 0x1D7D50 RwXbDrawWithState (cdecl): the vertex block escapes.
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride)
{
    g_blurEscape = (const void *)verts;
    g_blurSink = mode + count + stride;
    g_blurFp();
}
// esc431: the game pushes all four (cdecl); ours had mode/count in EAX/ECX. The address keeps it cdecl.
void *volatile g_pinRwXbDraw = (void *)&RwXbDrawWithState;      // 0x41EC0 914 -> 877
