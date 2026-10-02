// Stand-ins for XAPI (not LTCG) and xgraphicsltcg.lib / d3d8ltcg.lib (LTCG; inlined in the game).
#include <xtl.h>
#include <xgraphics.h>
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_xgFp)();
static volatile DWORD g_xgSink[8];

// XAPI (non-LTCG): standard stdcall; its result escapes.
LPVOID WINAPI XPhysicalAlloc(SIZE_T size, ULONG_PTR highest, ULONG_PTR align, DWORD protect)
{
    g_xgSink[0] = size + highest + align + protect;
    g_xgFp();
    return (LPVOID)g_xgSink[1];
}
PIN_FUNC(XPhysicalAlloc);

// 0x00360A7F: the library's resource-format encoder (cube flag in AL, height in ECX, eight stack
// arguments, ret 0x20). Writes the Format and Size words of the header.
DWORD __stdcall XGEncodeResource(bool cube, UINT height, UINT width, UINT depth, UINT levels,
                                 D3DFORMAT format, UINT pitch, UINT unused, DWORD *pFormat, DWORD *pSize)
{
    CONV_STACK(width); CONV_STACK(depth); CONV_STACK(levels); CONV_STACK(format);
    CONV_STACK(pitch); CONV_STACK(unused); CONV_STACK(pFormat); CONV_STACK(pSize);
    g_xgSink[2] = cube;
    g_xgSink[3] = height;
    g_xgFp();
    *pFormat = width + depth + levels + format;
    *pSize = pitch + unused;
    return 0;
}

__forceinline DWORD WINAPI XGSetSurfaceHeader(UINT Width, UINT Height, D3DFORMAT Format,
                                              IDirect3DSurface8 *pSurface, UINT Data, UINT Pitch)
{
    D3DSurface *s = (D3DSurface *)pSurface;
    XGEncodeResource(false, Height, Width, 1, 1, Format, Pitch, 0, &s->Format, &s->Size);
    s->Common = 1 | D3DCOMMON_TYPE_SURFACE;
    s->Lock = 0;
    s->Data = Data;
    s->Parent = NULL;
    return 0;
}
PIN_FUNC(XGSetSurfaceHeader);
