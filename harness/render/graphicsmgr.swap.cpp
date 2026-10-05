// Stand-ins for D3DDevice_Clear (0x34C2E0, ret 0x18) and D3DDevice_Swap (0x351090, ret 4) as the
// game calls them (plain stdcall, all arguments pushed), used by CGraphicsManager::OpenRenderWare
// (0x3D690). The real lib (linked for 0x3D890's inlined CreateTexture2) would give them registers.
#include <xtl.h>
#include "common/pin.h"

static void (*volatile g_gsFp)();
static volatile int g_gsSink;

void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_gsSink = (int)rects + count + flags + color + stencil + (int)z;
    g_gsFp();
}
PIN_FUNC(D3DDevice_Clear);

DWORD WINAPI D3DDevice_Swap(DWORD flags)
{
    g_gsSink = flags;
    g_gsFp();
    return g_gsSink;
}
PIN_FUNC(D3DDevice_Swap);

