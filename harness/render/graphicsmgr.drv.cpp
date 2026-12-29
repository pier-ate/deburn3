// Harness driver for src/render/graphicsmgr.cpp.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// 0x3D890: CreateSurface with the surface in EDI, three pushes, caller pops.
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "input/options.h"
#include "gamemodes/memorymanagerxbox.h"
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
#include "../../src/cg1/render2d/rendertarget.cpp" // the real CRenderTarget::CreateFromRasters (this ESI, raster EDI, z EBX)

void CreateTiledSurface(DWORD tileIndex, D3DSurface *surface, UINT width, UINT height, D3DFORMAT format);
void CreateSurface(D3DSurface *surface, UINT width, UINT height, D3DFORMAT format);

void __stdcall CreateBlurTargets(CGraphicsManager *gm);

CGraphicsManager g_graphicsManager;
bool g_pal50Hz;                 // 0x0045B9C0
char g_progressiveScan;                  // 0x0045B9B8
extern const int g_blurTextureSizes[];
D3DSurface g_blurSurfaces[4];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_graphicsManager.Construct();          // 0x3C8A0: this=EAX; its one call site in the game is 0x15C4C
    CreateTiledSurface(2, &g_blurSurfaces[0], 640, 480, D3DFMT_LIN_A8R8G8B8);
    CreateSurface(&g_blurSurfaces[1], 320, 240, D3DFMT_LIN_R5G6B5);
    CreateSurface(&g_blurSurfaces[2], 160, 120, D3DFMT_LIN_R5G6B5);
    CreateSurface(&g_blurSurfaces[3], 160, 120, D3DFMT_LIN_R5G6B5);
}
