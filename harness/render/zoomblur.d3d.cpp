// d3d8ltcg.lib stand-ins for DrawScreenBlur 0x461C0 (render/zoomblur): GetRenderTarget2 / SetRenderTarget
// from the shared set, plus the opaque D3DResource_Release.
#include "render/d3d.standins.cpp"
#include "common/pin.h"

// D3DDevice_GetBackBuffer2, expanded at 0x47453 in DrawScreenBlur (device +0x1A14, AddRef, no null
// test); the same body as viewrender.d3d.cpp's (esc495).
__forceinline D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT index)
{
    D3DSurface *s = ((D3DSurface **)((char *)D3D__pDevice + 0x1A14))[index];
    AddRefSurface(s);
    return s;
}
void *volatile g_pinBackBuffer23 = (void *)&D3DDevice_GetBackBuffer2;

static void (*volatile g_blurRelFp)();

// 0x34C8A0 D3DResource_Release (stdcall, opaque).
ULONG WINAPI D3DResource_Release(D3DResource *res)
{
    g_blurRelFp();
    return (ULONG)res;
}
PIN_FUNC(D3DResource_Release);
