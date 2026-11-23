// PC-port shim for the XDK's <xgraphics.h>: XG resource headers and swizzling (implemented by port/xd3d).
#pragma once
#include <xtl.h>
#include "xgmath.h"

extern "C" {
DWORD WINAPI XGSetSurfaceHeader(UINT Width, UINT Height, D3DFORMAT Format, D3DSurface *pSurface, UINT Data, UINT Pitch);
DWORD WINAPI XGSetTextureHeader(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                D3DTexture *pTexture, UINT Data, UINT Pitch);
VOID WINAPI XGSetPaletteHeader(DWORD Size, D3DPalette *pPalette, UINT Data);   // Size: D3DPALETTE_256 .. _32
DWORD WINAPI XGBytesPerPixelFromFormat(D3DFORMAT Format);
VOID WINAPI XGSwizzleRect(LPCVOID pSource, DWORD Pitch, LPCRECT pRect, LPVOID pDest, DWORD Width, DWORD Height,
                          CONST LPPOINT pPoint, DWORD BytesPerPixel);
}
