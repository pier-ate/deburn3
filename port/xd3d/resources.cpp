// PC port: Xbox D3D8 resources (port/include/xbox/xd3d8.h): headers with the Xbox layouts, memory behind Data.
//
// Xbox conventions kept: resource headers are { Common (reference counts, type), Data, Lock, Format, Size };
// a resource's Data is the physical address of its memory, as on the Xbox: resource memory is contiguous memory
// (port/include/port/contiguous.h), reached through XMem(Data) = the cached alias 0x80000000 | Data. Push-buffer
// resources keep a virtual address (D3DResource_Register). The backend copies (texcache.cpp) are made at draw time.
#include "xd3d.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Format: DMA 0-1, cube 2, border 3, dimension 4-7, format 8-15, levels 16-19, log2 width / height / depth 20-31
// Size (linear only): width-1 0-11, height-1 12-23, pitch/64-1 24-31
static DWORD Log2(DWORD n)
{
    DWORD r = 0;
    while ((1u << r) < n)
        r++;
    return r;
}
bool XIsLinear(DWORD fmt) { return (fmt >= 0x10 && fmt <= 0x20) || (fmt >= 0x2E && fmt <= 0x31) || fmt >= 0x35; }
bool XIsDepth(DWORD fmt) { return fmt >= 0x2A && fmt <= 0x31; }
DWORD XBitsPerPixel(DWORD fmt)
{
    switch (fmt) {
    case 0x00: case 0x01: case 0x0B: case 0x19: case 0x13: case 0x1B: case 0x1F: return 8;
    case 0x02: case 0x03: case 0x04: case 0x05: case 0x10: case 0x11: case 0x1A: case 0x1C: case 0x1D: case 0x20:
    case 0x16: case 0x17: case 0x24: case 0x25: case 0x27: case 0x28: case 0x29: case 0x2C: case 0x2D: case 0x30:
    case 0x31: case 0x32: case 0x35: case 0x37: case 0x38: case 0x39: return 16;
    case 0x0C: return 4;
    case 0x0E: case 0x0F: return 8;
    default: return 32;
    }
}
DWORD XWidthOf(const D3DPixelContainer *p) { return p->Size ? (p->Size & 0xFFF) + 1 : 1u << ((p->Format >> 20) & 0xF); }
DWORD XHeightOf(const D3DPixelContainer *p)
{
    return p->Size ? ((p->Size >> 12) & 0xFFF) + 1 : 1u << ((p->Format >> 24) & 0xF);
}
DWORD XPitchOf(const D3DPixelContainer *p)
{
    return p->Size ? (((p->Size >> 24) & 0xFF) + 1) * 64 : XWidthOf(p) * XBitsPerPixel(XFormatOf(p)) / 8;
}

void XSetPixelHeader(D3DPixelContainer *p, DWORD type, DWORD w, DWORD h, DWORD levels, D3DFORMAT fmt, DWORD data,
                     DWORD pitch)
{
    p->Common = type | 1;
    p->Data = data;
    p->Lock = 0;
    DWORD f = (DWORD)fmt;
    if (XIsLinear(f)) {
        if (!pitch)
            pitch = (w * XBitsPerPixel(f) / 8 + 63) & ~63u;
        p->Format = 0x00000029u | (f << 8) | (1u << 16);   // DMA A, dimension 2
        p->Size = (w - 1) | ((h - 1) << 12) | ((pitch / 64 - 1) << 24);
    } else {
        p->Format = 0x00000029u | (f << 8) | ((levels ? levels : 1) << 16) | (Log2(w) << 20) | (Log2(h) << 24);
        p->Size = 0;
    }
}

DWORD XLevelBytes(DWORD fmt, DWORD w, DWORD h)
{
    if (fmt == 0x0C || fmt == 0x0E || fmt == 0x0F) {   // DXT: 4x4 blocks
        DWORD bw = (w + 3) / 4, bh = (h + 3) / 4;
        return bw * bh * (fmt == 0x0C ? 8 : 16);
    }
    return w * h * XBitsPerPixel(fmt) / 8;
}
DWORD XTextureBytes(DWORD fmt, DWORD w, DWORD h, DWORD levels)
{
    DWORD total = 0;
    for (DWORD l = 0; l < (levels ? levels : 1); l++) {
        total += XLevelBytes(fmt, w, h);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return total;
}
DWORD XFaceBytes(const D3DPixelContainer *p)
{
    DWORD bytes = XTextureBytes(XFormatOf(p), XWidthOf(p), XHeightOf(p), XLevelsOf(p));
    return XIsCube(p) ? (bytes + 127) & ~127u : bytes;   // cube faces start 128-byte aligned
}

// Resource memory: contiguous, returned as the physical address a header's Data holds.
DWORD XAllocMemory(DWORD bytes) { return PortPhysical(PortContiguousAlloc(bytes ? bytes : 16, 0x80)); }
void XFreeMemory(DWORD data) { PortContiguousFree(PortContiguousVirtual(data)); }

// ---- reference counts and destruction ----
extern "C" ULONG WINAPI D3DResource_AddRef(D3DResource *r) { return ++r->Common & D3DCOMMON_REFCOUNT_MASK; }
void __cdecl D3D_DestroyResource(D3DResource *r)   // the game declares it with C++ linkage
{
    XForgetResource(r);
    // headers the port allocated (D3DCREATED) are freed with their memory; game-owned headers only lose Data
    if ((r->Common & D3DCOMMON_D3DCREATED) && r != &g_xd3d.backBuffer && r != &g_xd3d.depthBuffer) {
        DWORD type = r->Common & 0x70000;
        if (!(type == D3DCOMMON_TYPE_SURFACE && ((D3DSurface *)r)->Parent))   // a level shares its texture's memory
            XFreeMemory(r->Data);
        free(r);
    }
}
// The library name (d3d8ltcg D3D::DestroyResource 0x34C750), which src/ declares since f41b / f41c (render2d/batch2d,
// radialblur, render/lensflare): the same body. D3D_DestroyResource stays for the TUs that still use the stand-in name.
namespace D3D { void __stdcall DestroyResource(D3DResource *r) { D3D_DestroyResource(r); } }
extern "C" ULONG WINAPI D3DResource_Release(D3DResource *r)
{
    if (!r)
        return 0;
    DWORD count = r->Common & D3DCOMMON_REFCOUNT_MASK;
    if (count <= 1) {
        if (r == &g_xd3d.backBuffer || r == &g_xd3d.depthBuffer)
            return 0;
        D3D_DestroyResource(r);
        return 0;
    }
    r->Common--;
    return count - 1;
}
extern "C" void WINAPI D3DResource_Register(D3DResource *r, void *base)
{
    // the resource's offset becomes an address in `base`: physical, except for push buffers (as the Xbox's)
    DWORD data = r->Data + (DWORD)(size_t)base;
    if ((r->Common & D3DCOMMON_TYPE_MASK) != D3DCOMMON_TYPE_PUSHBUFFER)
        data &= 0x0FFFFFFF;
    r->Data = data;
}
ULONG WINAPI D3DResource::AddRef() { return D3DResource_AddRef(this); }
ULONG WINAPI D3DResource::Release() { return D3DResource_Release(this); }
BOOL WINAPI D3DResource::IsBusy() { return FALSE; }
void WINAPI D3DResource::BlockUntilNotBusy() {}
void WINAPI D3DResource::Register(void *base) { D3DResource_Register(this, base); }

// ---- creation ----
static D3DTexture *NewTexture(UINT w, UINT h, UINT levels, D3DFORMAT fmt, DWORD type)
{
    if (!levels) {
        levels = 1;
        for (UINT s = w > h ? w : h; s > 1; s >>= 1)
            levels++;
    }
    D3DTexture *t = (D3DTexture *)calloc(1, sizeof(D3DTexture));
    DWORD bytes = XIsLinear(fmt) ? ((w * XBitsPerPixel(fmt) / 8 + 63) & ~63u) * h : XTextureBytes(fmt, w, h, levels);
    XSetPixelHeader(t, type | D3DCOMMON_D3DCREATED, w, h, levels, fmt, XAllocMemory(bytes), 0);
    return t;
}

extern "C" HRESULT WINAPI D3DDevice_CreateTexture(UINT w, UINT h, UINT levels, DWORD, D3DFORMAT fmt, D3DPOOL,
                                                  D3DTexture **out)
{
    *out = NewTexture(w, h, levels, fmt, D3DCOMMON_TYPE_TEXTURE);
    return S_OK;
}
extern "C" D3DTexture *WINAPI D3DDevice_CreateTexture2(DWORD w, DWORD h, DWORD depth, DWORD levels, DWORD,
                                                       D3DFORMAT fmt, D3DRESOURCETYPE type)
{
    D3DTexture *t = NewTexture(w, h, levels, fmt, D3DCOMMON_TYPE_TEXTURE);
    if (type == D3DRTYPE_CUBETEXTURE) {
        t->Format |= 4;   // cube map: six faces of memory
        DWORD bytes = XFaceBytes(t) * 6;
        XFreeMemory(t->Data);
        t->Data = XAllocMemory(bytes);
    }
    (void)depth;
    return t;
}
extern "C" D3DSurface *WINAPI D3DDevice_CreateSurface2(DWORD w, DWORD h, DWORD, D3DFORMAT fmt)
{
    D3DSurface *s = (D3DSurface *)calloc(1, sizeof(D3DSurface));
    DWORD pitch = (w * XBitsPerPixel(fmt) / 8 + 63) & ~63u;
    XSetPixelHeader(s, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, fmt, XAllocMemory(pitch * h), pitch);
    return s;
}
extern "C" D3DVertexBuffer *WINAPI D3DDevice_CreateVertexBuffer2(UINT length)
{
    D3DVertexBuffer *vb = (D3DVertexBuffer *)calloc(1, sizeof(D3DVertexBuffer));
    vb->Common = D3DCOMMON_TYPE_VERTEXBUFFER | D3DCOMMON_D3DCREATED | 1;
    vb->Data = XAllocMemory(length);
    return vb;
}

// Byte offset of a level / face inside a texture's memory.
static DWORD LevelOffset(D3DPixelContainer *t, UINT level, UINT face, DWORD *w, DWORD *h)
{
    DWORD fmt = XFormatOf(t), lw = XWidthOf(t), lh = XHeightOf(t);
    DWORD off = face * XFaceBytes(t);
    for (UINT l = 0; l < level; l++) {
        off += XLevelBytes(fmt, lw, lh);
        lw = lw > 1 ? lw / 2 : 1;
        lh = lh > 1 ? lh / 2 : 1;
    }
    *w = lw;
    *h = lh;
    return off;
}
static D3DSurface *LevelSurface(D3DPixelContainer *t, UINT level, UINT face)
{
    DWORD w, h, off = LevelOffset(t, level, face, &w, &h);
    D3DSurface *s = (D3DSurface *)calloc(1, sizeof(D3DSurface));
    DWORD fmt = XFormatOf(t);
    XSetPixelHeader(s, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, (D3DFORMAT)fmt, t->Data + off,
                    XIsLinear(fmt) ? XPitchOf(t) : 0);
    s->Parent = (D3DBaseTexture *)t;
    return s;
}
extern "C" HRESULT WINAPI D3DTexture_GetSurfaceLevel(D3DTexture *t, UINT level, D3DSurface **out)
{
    *out = LevelSurface(t, level, 0);
    return S_OK;
}
HRESULT WINAPI D3DTexture::GetSurfaceLevel(UINT level, D3DSurface **out)
{
    return D3DTexture_GetSurfaceLevel(this, level, out);
}
extern "C" D3DSurface *WINAPI D3DCubeTexture_GetCubeMapSurface2(D3DCubeTexture *t, D3DCUBEMAP_FACES face, UINT level)
{
    return LevelSurface(t, level, face);
}

static void Describe(D3DPixelContainer *p, DWORD w, DWORD h, DWORD type, D3DSURFACE_DESC *d)
{
    d->Format = (D3DFORMAT)XFormatOf(p);
    d->Type = (D3DRESOURCETYPE)type;
    d->Usage = 0;
    d->Width = w;
    d->Height = h;
    d->Size = XIsLinear(XFormatOf(p)) ? XPitchOf(p) * h : XLevelBytes(XFormatOf(p), w, h);
    d->MultiSampleType = D3DMULTISAMPLE_NONE;
}
extern "C" HRESULT WINAPI D3DTexture_GetLevelDesc(D3DTexture *t, UINT level, D3DSURFACE_DESC *d)
{
    DWORD w, h;
    LevelOffset(t, level, 0, &w, &h);
    Describe(t, w, h, D3DRTYPE_TEXTURE, d);
    return S_OK;
}
HRESULT WINAPI D3DSurface::GetDesc(D3DSURFACE_DESC *d)
{
    Describe(this, XWidthOf(this), XHeightOf(this), 1 /*D3DRTYPE_SURFACE*/, d);
    return S_OK;
}
extern "C" HRESULT WINAPI D3DTexture_LockRect(D3DTexture *t, UINT level, D3DLOCKED_RECT *lr, CONST RECT *, DWORD)
{
    DWORD w, h, off = LevelOffset(t, level, 0, &w, &h);
    lr->pBits = XMem(t->Data + off);
    lr->Pitch = XIsLinear(XFormatOf(t)) ? XPitchOf(t) : w * XBitsPerPixel(XFormatOf(t)) / 8;
    return S_OK;
}
extern "C" void WINAPI D3DSurface_LockRect(D3DSurface *s, D3DLOCKED_RECT *lr, CONST RECT *, DWORD)
{
    lr->pBits = XMem(s->Data);
    lr->Pitch = XPitchOf(s);
}
extern "C" HRESULT WINAPI D3DVertexBuffer_Lock(D3DVertexBuffer *vb, UINT offset, UINT, BYTE **out, DWORD)
{
    *out = XMem(vb->Data) + offset;
    return S_OK;
}
extern "C" void WINAPI D3DCubeTexture_LockRect(D3DCubeTexture *t, D3DCUBEMAP_FACES face, UINT level, D3DLOCKED_RECT *lr,
                                               CONST RECT *, DWORD)
{
    DWORD w, h, off = LevelOffset(t, level, face, &w, &h);
    lr->pBits = XMem(t->Data + off);
    lr->Pitch = XIsLinear(XFormatOf(t)) ? XPitchOf(t) : w * XBitsPerPixel(XFormatOf(t)) / 8;
}
// 0x34FC10 / 0x34FCA0: the cached address of the memory. The Xbox waits first for draws that still read it; here every
// draw takes its vertices, and every texture its palette, when it is submitted, so nothing is ever pending.
extern "C" BYTE *WINAPI D3DVertexBuffer_Lock2(D3DVertexBuffer *vb, DWORD) { return XMem(vb->Data); }
extern "C" D3DCOLOR *WINAPI D3DPalette_Lock2(D3DPalette *p, DWORD) { return (D3DCOLOR *)XMem(p->Data); }
extern "C" void WINAPI D3DResource_BlockUntilNotBusy(D3DResource *) {}
extern "C" BOOL WINAPI D3DDevice_IsFencePending(DWORD) { return FALSE; }

// 0x34D060: the 2D engine copies pixels as they are, between surfaces of one format. Swizzled and compressed surfaces
// are copied whole, whatever the rectangles say; the others by rectangles (NULL: the whole source, to the same place).
// Only the surfaces' memory is copied: pixels that the graphics card drew (a render target's) are not in it.
extern "C" void WINAPI D3DDevice_CopyRects(D3DSurface *src, CONST RECT *rects, UINT count, D3DSurface *dst, CONST POINT *points)
{
    DWORD w, h, fmt = XFormatOf(src);
    if (XTargetTexture(src->Data, &w, &h) || XTargetTexture(dst->Data, &w, &h) || src->Data == g_xd3d.backBuffer.Data ||
        dst->Data == g_xd3d.backBuffer.Data) {
        static bool s_warned;
        if (!s_warned)
            fprintf(stderr, "deburn3: xd3d: CopyRects of a render target is not done\n");
        s_warned = true;
        return;
    }
    if (!XIsLinear(fmt)) {
        memcpy(XMem(dst->Data), XMem(src->Data), XLevelBytes(XFormatOf(dst), XWidthOf(dst), XHeightOf(dst)));
        return;
    }
    DWORD bpp = XBitsPerPixel(fmt) / 8, sp = XPitchOf(src), dp = XPitchOf(dst);
    for (UINT i = 0; i < (count ? count : 1); i++) {
        RECT r = rects ? rects[i] : RECT{0, 0, (LONG)XWidthOf(src), (LONG)XHeightOf(src)};
        POINT p = points ? points[i] : POINT{r.left, r.top};
        for (LONG y = 0; y < r.bottom - r.top; y++)
            memmove(XMem(dst->Data) + (p.y + y) * dp + p.x * bpp, XMem(src->Data) + (r.top + y) * sp + r.left * bpp,
                    (r.right - r.left) * bpp);
    }
}

// ---- XG (xgraphics.h) ----
extern "C" DWORD WINAPI XGBytesPerPixelFromFormat(D3DFORMAT fmt) { return XBitsPerPixel((DWORD)fmt) / 8; }

// Swizzled offset (in texels) of (x, y) in a w x h power-of-two image: x and y bits interleaved, x first.
static DWORD SwizzleOffset(DWORD x, DWORD y, DWORD w, DWORD h)
{
    DWORD off = 0, bit = 1;
    for (DWORD i = 1; i < w || i < h; i <<= 1) {
        if (i < w) { if (x & i) off |= bit; bit <<= 1; }
        if (i < h) { if (y & i) off |= bit; bit <<= 1; }
    }
    return off;
}

// Linear source rectangle (all of it when pRect is NULL; pitch 0 = tight) -> swizzled destination of
// width x height, at pPoint (NULL = the rectangle's own position).
extern "C" VOID WINAPI XGSwizzleRect(LPCVOID src, DWORD pitch, LPCRECT rect, LPVOID dst, DWORD w, DWORD h,
                                     CONST LPPOINT point, DWORD bpp)
{
    RECT r = rect ? *rect : RECT{0, 0, (LONG)w, (LONG)h};
    LONG dx = point ? point->x : r.left, dy = point ? point->y : r.top;
    DWORD rw = (DWORD)(r.right - r.left), rh = (DWORD)(r.bottom - r.top);
    if (!pitch)
        pitch = (DWORD)r.right * bpp;
    for (DWORD y = 0; y < rh; y++) {
        const BYTE *s = (const BYTE *)src + (size_t)(r.top + y) * pitch + (size_t)r.left * bpp;
        for (DWORD x = 0; x < rw; x++)
            memcpy((BYTE *)dst + (size_t)SwizzleOffset(dx + x, dy + y, w, h) * bpp, s + (size_t)x * bpp, bpp);
    }
}
// 0x361BB4, the way back: the rectangle (NULL: all) of a swizzled width x height source -> rows at pPoint (NULL: 0, 0);
// pitch 0 = the source's width.
extern "C" VOID WINAPI XGUnswizzleRect(LPCVOID src, DWORD w, DWORD h, LPCRECT rect, LPVOID dst, DWORD pitch,
                                       CONST LPPOINT point, DWORD bpp)
{
    RECT r = rect ? *rect : RECT{0, 0, (LONG)w, (LONG)h};
    LONG dx = point ? point->x : 0, dy = point ? point->y : 0;
    if (!pitch)
        pitch = w * bpp;
    for (LONG y = 0; y < r.bottom - r.top; y++)
        for (LONG x = 0; x < r.right - r.left; x++)
            memcpy((BYTE *)dst + (size_t)(dy + y) * pitch + (size_t)(dx + x) * bpp,
                   (const BYTE *)src + (size_t)SwizzleOffset(r.left + x, r.top + y, w, h) * bpp, bpp);
}
extern "C" DWORD WINAPI XGSetSurfaceHeader(UINT w, UINT h, D3DFORMAT fmt, D3DSurface *s, UINT data, UINT pitch)
{
    XSetPixelHeader(s, D3DCOMMON_TYPE_SURFACE, w, h, 1, fmt, data, pitch);
    s->Parent = 0;
    // the XDK returns the size of the pixel data (callers lay buffers out with it), not of the header
    return XIsLinear(XFormatOf(s)) ? XPitchOf(s) * h : XFaceBytes(s);
}
extern "C" VOID WINAPI XGSetPaletteHeader(DWORD size, D3DPalette *p, UINT data)
{
    p->Common = D3DCOMMON_TYPE_PALETTE | 1 | (size << 30);   // D3DPALETTE_COMMON_PALETTESIZE in bits 30-31
    p->Data = data;
    p->D3DResource::Lock = 0;
}
extern "C" DWORD WINAPI XGSetTextureHeader(UINT w, UINT h, UINT levels, DWORD, D3DFORMAT fmt, D3DPOOL,
                                           D3DTexture *t, UINT data, UINT pitch)
{
    XSetPixelHeader(t, D3DCOMMON_TYPE_TEXTURE, w, h, levels, fmt, data, pitch);
    // the XDK returns the size of the texture data, not of the header: CMovieFrame::Create 0x1C9200 places the
    // movie's second frame buffer after the first with it (with sizeof(D3DTexture) the two overlapped 0x80 apart
    // and the menu movie jumped 32 pixels left/right every frame)
    return XIsLinear(XFormatOf(t)) ? XPitchOf(t) * h : XFaceBytes(t);
}
