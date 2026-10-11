// d3d8ltcg.lib stand-ins for DrawScreenBlur 0x461C0 (render_023): GetRenderTarget2 / SetRenderTarget
// from the shared set, plus the opaque D3DResource_Release.
#include "render/d3d.standins.cpp"
#include "common/pin.h"

static void (*volatile g_blurRelFp)();

// 0x34C8A0 D3DResource_Release (stdcall, opaque).
ULONG WINAPI D3DResource_Release(D3DResource *res)
{
    g_blurRelFp();
    return (ULONG)res;
}
PIN_FUNC(D3DResource_Release);
