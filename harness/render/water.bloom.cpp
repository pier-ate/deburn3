// Stand-ins for RenderBloom 0x3E520 (src/render/water.cpp): the d3d8ltcg.lib calls it makes out of line.
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_bloomFp)();
static volatile int g_bloomSink, g_bloomSink2, g_bloomSink3;
static const void *volatile g_bloomEscape;

// 0x34DCA0 D3DDevice_SetTexture (ret 8, plain stdcall).
void WINAPI D3DDevice_SetTexture(DWORD stage, D3DBaseTexture *tex)
{
    g_bloomEscape = tex;
    g_bloomSink = (int)stage;
    g_bloomFp();
}
PIN_FUNC(D3DDevice_SetTexture);

// 0x34CEF0 D3DDevice_SetRenderTargetFast: surface on the stack (ret 4), the flags in EBX.
void WINAPI D3DDevice_SetRenderTargetFast(D3DSurface *rt, D3DSurface *z, DWORD flags)
{
    CONV_STACK(rt);
    g_bloomEscape = rt;
    for (int i = 0; i < g_bloomSink2; i++)
        for (int j = 0; j < g_bloomSink3; j++) {
            g_bloomFp();
            g_bloomSink = i + j;
        }
    g_bloomSink = *(int *)z;
    g_bloomSink2 = ((int *)z)[5];
}
