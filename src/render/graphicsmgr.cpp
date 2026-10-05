// graphicsmgr (config/tu_split.csv tu 75, 0x3C8A0-0x3D9E0, .CRT$XCU segment 69).
// CGraphicsManager (include/render/graphicsmgr.h): RenderWare/D3D start-up, shaders and the
// manager's own render targets.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <xgraphics.h>
#include "render/graphicsmgr.h"

// FUNCTION: 0x0003d4a0
// Bits per pixel of the render-target formats the manager creates (0 for anything else).
UINT GetFormatBitsPerPixel(D3DFORMAT format)
{
    switch (format) {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_LIN_A8R8G8B8:
    case D3DFMT_LIN_X8R8G8B8:
    case D3DFMT_LIN_D24S8:
        return 32;
    case D3DFMT_X1R5G5B5:
    case D3DFMT_R5G6B5:
    case D3DFMT_LIN_R5G6B5:
    case D3DFMT_LIN_X1R5G5B5:
        return 16;
    }
    return 0;
}

// FUNCTION: 0x0003d620
// A linear surface in its own contiguous write-combined memory (the reduced-size blur targets).
void CreateSurface(D3DSurface *surface, UINT width, UINT height, D3DFORMAT format)
{
    UINT pitch = GetFormatBitsPerPixel(format) * width >> 3;
    DWORD data = (DWORD)XPhysicalAlloc(pitch * height, MAXULONG_PTR, D3DTILE_ALIGNMENT,
                                       PAGE_READWRITE | PAGE_WRITECOMBINE) & 0x7FFFFFFF;
    XGSetSurfaceHeader(width, height, format, surface, data, pitch);
}

// FUNCTION: 0x0003d500
// The same for a tiled render target: tile register `tileIndex` covers the surface, with the
// height rounded up to 16 lines and the size to the tile alignment.
void CreateTiledSurface(DWORD tileIndex, D3DSurface *surface, UINT width, UINT height, D3DFORMAT format)
{
    UINT pitch = GetFormatBitsPerPixel(format) * width >> 3;
    DWORD data = (DWORD)XPhysicalAlloc(pitch * height, MAXULONG_PTR, D3DTILE_ALIGNMENT,
                                       PAGE_READWRITE | PAGE_WRITECOMBINE) & 0x7FFFFFFF;
    XGSetSurfaceHeader(width, height, format, surface, data, pitch);
    D3DDevice_SetTile(tileIndex, NULL);

    D3DTILE tile;
    tile.Flags = 0;
    tile.pMemory = (void *)(surface->Data | 0x80000000);
    tile.Size = (((height + 15) & ~15) * pitch + D3DTILE_ALIGNMENT - 1) & ~(D3DTILE_ALIGNMENT - 1);
    tile.Pitch = pitch;
    tile.ZStartTag = 0;
    tile.ZOffset = 0;
    D3DDevice_SetTile(tileIndex, &tile);
}

// Side lengths of the square blur textures (0x003876C4, .rdata; defined in the data TU).
extern const int g_blurTextureSizes[4];

// FUNCTION: 0x0003d890 (NONMATCHING only register homes: the game keeps `this` in EBX and the size-table pointer in EBP, with the texture/surface store pointer based at this+0x86C in EBX; mine swaps EBX/EBP; tried: index loop, pointer-walk over slots, size pointer + index from difference, direct m_blurSurfaces expressions; needs HARNESS-LINK /d2:-inlT60)
// Creates the manager's off-screen targets: the tiled 640x480 target and three reduced linear
// ones, then four R5G6B5 textures (256, 128, 64, 32) with their level-0 surfaces as render
// targets (d3d8ltcg.lib's CreateTexture2 / GetSurfaceLevel2 are inlined here).
void __stdcall CreateBlurTargets(CGraphicsManager *gm)
{
    CreateTiledSurface(2, (D3DSurface *)gm->m_blurSurfaces[0], 640, 480, D3DFMT_LIN_A8R8G8B8);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[1], 320, 240, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[2], 160, 120, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[3], 160, 120, D3DFMT_LIN_R5G6B5);

    for (int i = 0; i < 4; i++) {
        D3DTexture *tex = D3DDevice_CreateTexture2(g_blurTextureSizes[i], g_blurTextureSizes[i], 1, 1, 0,
                                                   D3DFMT_R5G6B5, D3DRTYPE_TEXTURE);
        gm->m_blurTextures[i] = tex;
        gm->m_renderTargets[i] = D3DTexture_GetSurfaceLevel2(tex, 0);
    }
    gm->m_renderTargetCount = 4;
}
