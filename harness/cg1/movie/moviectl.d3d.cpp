// esc15: superseded. The driver now links the real d3d8ltcg.lib, xgraphicsltcg.lib (CIL, they join LTCG) and
// xmv.lib (see the HARNESS-LINK line in moviectl.drv.cpp); these stand-ins are kept for reference only.
#if 0
// Stand-ins for the xgraphicsltcg/d3d8ltcg code that moviectl's CMovieFrame::Create inlines, and the
// XMV library (non-LTCG, stdcall).
#include <xtl.h>
#include <xgraphics.h>
#include <xmv.h>
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_libFp)();
static volatile DWORD g_libSink[8];

// 0x360A7F: resource-format encoder (cube flag in AL, height in ECX, eight stack args, ret 0x20).
DWORD __stdcall XGEncodeResource(bool cube, UINT height, UINT width, UINT depth, UINT levels,
                                 D3DFORMAT format, UINT pitch, UINT unused, DWORD *pFormat, DWORD *pSize)
{
    CONV_STACK(width); CONV_STACK(depth); CONV_STACK(levels); CONV_STACK(format);
    CONV_STACK(pitch); CONV_STACK(unused); CONV_STACK(pFormat); CONV_STACK(pSize);
    g_libSink[2] = cube;
    g_libSink[3] = height;
    g_libFp();
    *pFormat = width + depth + levels + format;
    *pSize = pitch + unused;
    return g_libSink[4];
}

__forceinline DWORD WINAPI XGSetTextureHeader(UINT Width, UINT Height, UINT Levels, DWORD Usage,
                                              D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture8 *pTexture,
                                              UINT Data, UINT Pitch)
{
    D3DTexture *t = (D3DTexture *)pTexture;
    DWORD size = XGEncodeResource(false, Height, Width, Levels, 1, Format, Pitch, 0, &t->Format, &t->Size);
    t->Common = 1 | D3DCOMMON_TYPE_TEXTURE;
    t->Lock = 0;
    t->Data = Data;
    return size;
}
void *volatile g_pinXGSetTextureHeader = (void *)&XGSetTextureHeader;

// 0x352290 (stdcall, 8 stack args) and 0x34FA80 (data=EAX, parent=EDI, two stack args, ret 8).
void __stdcall D3D_GetLevelInfo(D3DBaseTexture *tex, UINT level, UINT face, DWORD *data, DWORD *a,
                                DWORD *b, DWORD *format, DWORD *size)
{
    CONV_STACK(tex); CONV_STACK(level); CONV_STACK(face); CONV_STACK(data); CONV_STACK(a);
    CONV_STACK(b); CONV_STACK(format); CONV_STACK(size);
    g_libFp();
    *data = tex->Data + level + face;
    *a = 1; *b = 2;
    *format = tex->Format;
    *size = tex->Size;
}
struct SD3DSurfaceMaker
{
    D3DSurface *Make(DWORD format, DWORD size);
};
DWORD g_surfaceData;
D3DBaseTexture *g_surfaceParent;
D3DSurface *__stdcall D3D_CreateSurface(DWORD data, D3DBaseTexture *parent, DWORD format, DWORD size)
{
    CONV_STACK(format); CONV_STACK(size);
    g_surfaceData = data;
    g_surfaceParent = parent;
    g_libFp();
    D3DSurface *s = (D3DSurface *)g_libSink[5];
    s->Format = format;
    s->Size = size;
    s->Parent = parent;
    if (parent->Common & 0xffff)
        g_surfaceParent = parent;
    return s;
}

__forceinline D3DSurface *WINAPI D3DTexture_GetSurfaceLevel2(D3DTexture *pThis, UINT Level)
{
    DWORD data, a, b, format, size;
    D3D_GetLevelInfo(pThis, Level, 0, &data, &a, &b, &format, &size);
    return D3D_CreateSurface(data, pThis, format, size);
}
void *volatile g_pinGetSurfaceLevel2 = (void *)&D3DTexture_GetSurfaceLevel2;

HRESULT __stdcall XMVDecoder_CreateDecoderForFile(DWORD flags, LPCSTR file, XMVDecoder **dec)
{ g_libSink[0] = flags + (DWORD)file; g_libFp(); *dec = (XMVDecoder *)g_libSink[1]; return 0; }
void __stdcall XMVDecoder_GetVideoDescriptor(XMVDecoder *dec, XMVVIDEO_DESC *d)
{ g_libSink[0] = (DWORD)dec; g_libFp(); d->Width = g_libSink[1]; d->Height = g_libSink[2]; d->FramesPerSecond = g_libSink[3]; }
HRESULT __stdcall XMVDecoder_GetNextFrame(XMVDecoder *dec, IDirect3DSurface8 *s, XMVRESULT *r, DWORD *t)
{ g_libSink[0] = (DWORD)dec + (DWORD)s; g_libFp(); *r = (XMVRESULT)g_libSink[1]; *t = g_libSink[2]; return 0; }
PIN_FUNC(XMVDecoder_CreateDecoderForFile);
PIN_FUNC(XMVDecoder_GetVideoDescriptor);
PIN_FUNC(XMVDecoder_GetNextFrame);

#endif
