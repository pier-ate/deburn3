// d3d8ltcg.lib stand-ins for HudBeginBatch (0x1C72F0): GetRenderTarget and GetViewport are inlined
// in the game; GetDesc reaches D3D::PixelJar::Get2DSurfaceDesc (0x3521F0, surface=EDI, desc=ESI,
// level=EBX), Release is the plain stdcall at 0x34C8A0, AddRef (parent of a surface) 0x34C860.
#include "../../render/d3d.standins.cpp"

static void (*volatile g_d3dHook)();
static volatile DWORD g_d3dSink;

// 0x3521F0: three callee-saved registers, each used twice after an opaque call (declared in
// reverse order of the registers EBX, EDI, ESI).
static volatile int g_d3dSinkA;
static volatile D3DResource *volatile g_d3dSinkB;
static D3DSURFACE_DESC *volatile g_d3dSinkC;
__declspec(noinline) void D3D_Get2DSurfaceDesc(int level, D3DResource *surface, D3DSURFACE_DESC *desc)
{
    g_d3dHook();
    g_d3dSinkA = level;
    g_d3dSinkB = surface;
    g_d3dSinkC = desc;
    g_d3dHook();
    g_d3dSinkA = level;
    g_d3dSinkB = surface;
    g_d3dSinkC = desc;
}
__forceinline void WINAPI D3DSurface_GetDesc(D3DSurface *pThis, D3DSURFACE_DESC *pDesc) { D3D_Get2DSurfaceDesc(0, pThis, pDesc); }

// 0x34C8A0 (stdcall, one argument).
__declspec(noinline) ULONG WINAPI D3DResource_Release(D3DResource *res) { g_d3dHook(); return (ULONG)res; }

__forceinline void WINAPI D3DDevice_GetViewport(D3DVIEWPORT8 *pViewport)
{
    // esc205: the library's `CDevice *pDevice = g_pDevice;` local (d3d8 API bodies read the device into a
    // local first). With the global read inline the device pointer went to ECX (0x1C72F0 score 11 -> MATCH).
    D3DDeviceState *dev = DEV;
    *pViewport = *(const D3DVIEWPORT8 *)((const char *)dev + 0xEE0);
}
void *volatile g_pinHudD3D[] = { (void *)&D3DSurface_GetDesc, (void *)&D3DResource_Release, (void *)&D3DDevice_GetViewport };
