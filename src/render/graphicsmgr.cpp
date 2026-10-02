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
