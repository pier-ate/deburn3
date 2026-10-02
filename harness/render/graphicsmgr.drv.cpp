// Harness driver for src/render/graphicsmgr.cpp.
// 0x3D890: CreateSurface with the surface in EDI, three pushes, caller pops.
#include <xtl.h>
#include "render/graphicsmgr.h"

void CreateTiledSurface(DWORD tileIndex, D3DSurface *surface, UINT width, UINT height, D3DFORMAT format);
void CreateSurface(D3DSurface *surface, UINT width, UINT height, D3DFORMAT format);

CGraphicsManager g_graphicsManager;
D3DSurface g_blurSurfaces[4];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CreateTiledSurface(2, &g_blurSurfaces[0], 640, 480, D3DFMT_LIN_A8R8G8B8);
    CreateSurface(&g_blurSurfaces[1], 320, 240, D3DFMT_LIN_R5G6B5);
    CreateSurface(&g_blurSurfaces[2], 160, 120, D3DFMT_LIN_R5G6B5);
    CreateSurface(&g_blurSurfaces[3], 160, 120, D3DFMT_LIN_R5G6B5);
}
