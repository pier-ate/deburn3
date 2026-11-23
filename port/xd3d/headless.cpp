// PC port: HEADLESS STUBS of the Xbox D3D8 / XG API (port/include/xbox/xd3d8.h, port/include/xgraphics.h).
//
// Nothing is drawn. Every call records its state in one place (XD3DState below) and returns success; resources
// are real objects (Xbox header layouts, memory behind Data) so code that fills or reads them keeps working.
// The Vulkan backend (port/xd3d, docs/research/pc-port.md) replaces this file and takes the state over from the
// same structure.
//
// Xbox conventions kept: resource headers are { Common (reference counts, type), Data, Lock, Format, Size };
// a resource's Data is the physical address of its memory, as on the Xbox: resource memory is contiguous memory
// (port/include/port/contiguous.h), reached through Mem(Data) = the cached alias 0x80000000 | Data. Push-buffer
// resources keep a virtual address (D3DResource_Register).
#include <xtl.h>
#include <xgraphics.h>
#include <port/contiguous.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- Xbox header encodings ----
enum {
    D3DCOMMON_REFCOUNT_MASK = 0x0000FFFF,
    D3DCOMMON_TYPE_VERTEXBUFFER = 0x00000000,
    D3DCOMMON_TYPE_PALETTE = 0x00030000,
    D3DCOMMON_TYPE_TEXTURE = 0x00040000,
    D3DCOMMON_TYPE_SURFACE = 0x00050000,
    D3DCOMMON_INTREFCOUNT_1 = 0x00080000,
    D3DCOMMON_D3DCREATED = 0x01000000,
};
// Format: DMA 0-1, cube 2, border 3, dimension 4-7, format 8-15, levels 16-19, log2 width / height / depth 20-31
// Size (linear only): width-1 0-11, height-1 12-23, pitch/64-1 24-31
static DWORD Log2(DWORD n)
{
    DWORD r = 0;
    while ((1u << r) < n)
        r++;
    return r;
}
static bool IsLinear(DWORD fmt) { return (fmt >= 0x10 && fmt <= 0x20) || (fmt >= 0x2E && fmt <= 0x31) || fmt >= 0x35; }
static DWORD BitsPerPixel(DWORD fmt)
{
    switch (fmt) {
    case 0x00: case 0x01: case 0x0B: case 0x19: case 0x13: case 0x1A: case 0x1B: case 0x1F: return 8;
    case 0x02: case 0x03: case 0x04: case 0x05: case 0x10: case 0x11: case 0x1C: case 0x1D: case 0x28:
    case 0x2C: case 0x30: case 0x31: return 16;
    case 0x0C: return 4;
    case 0x0E: case 0x0F: return 8;
    default: return 32;
    }
}
static DWORD FormatOf(const D3DPixelContainer *p) { return (p->Format >> 8) & 0xFF; }
static DWORD WidthOf(const D3DPixelContainer *p)
{
    return p->Size ? (p->Size & 0xFFF) + 1 : 1u << ((p->Format >> 20) & 0xF);
}
static DWORD HeightOf(const D3DPixelContainer *p)
{
    return p->Size ? ((p->Size >> 12) & 0xFFF) + 1 : 1u << ((p->Format >> 24) & 0xF);
}
static DWORD PitchOf(const D3DPixelContainer *p)
{
    return p->Size ? (((p->Size >> 24) & 0xFF) + 1) * 64 : WidthOf(p) * BitsPerPixel(FormatOf(p)) / 8;
}

static void SetPixelHeader(D3DPixelContainer *p, DWORD type, DWORD w, DWORD h, DWORD levels, D3DFORMAT fmt,
                           DWORD data, DWORD pitch)
{
    p->Common = type | 1;
    p->Data = data;
    p->Lock = 0;
    DWORD f = (DWORD)fmt;
    if (IsLinear(f)) {
        if (!pitch)
            pitch = (w * BitsPerPixel(f) / 8 + 63) & ~63u;
        p->Format = 0x00000029u | (f << 8) | (1u << 16);   // DMA A, dimension 2
        p->Size = (w - 1) | ((h - 1) << 12) | ((pitch / 64 - 1) << 24);
    } else {
        p->Format = 0x00000029u | (f << 8) | ((levels ? levels : 1) << 16) | (Log2(w) << 20) | (Log2(h) << 24);
        p->Size = 0;
    }
}

static DWORD LevelBytes(DWORD fmt, DWORD w, DWORD h)
{
    if (fmt == 0x0C || fmt == 0x0E || fmt == 0x0F) {   // DXT: 4x4 blocks
        DWORD bw = (w + 3) / 4, bh = (h + 3) / 4;
        return bw * bh * (fmt == 0x0C ? 8 : 16);
    }
    return w * h * BitsPerPixel(fmt) / 8;
}
static DWORD TextureBytes(DWORD fmt, DWORD w, DWORD h, DWORD levels)
{
    DWORD total = 0;
    for (DWORD l = 0; l < (levels ? levels : 1); l++) {
        total += LevelBytes(fmt, w, h);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return total;
}

// Resource memory: contiguous, returned as the physical address a header's Data holds.
static DWORD AllocMemory(DWORD bytes) { return PortPhysical(PortContiguousAlloc(bytes ? bytes : 16, 0x80)); }
static void FreeMemory(DWORD data) { PortContiguousFree(PortContiguousVirtual(data)); }
static BYTE *Mem(DWORD data) { return (BYTE *)PortContiguousVirtual(data); }

// ---- the recorded state (what the real backend takes over) ----
struct XD3DState {
    D3DPRESENT_PARAMETERS present;
    D3DSurface backBuffer, depthBuffer;
    D3DSurface *renderTarget, *depthStencil;
    D3DBaseTexture *textures[4];
    D3DPalette *palettes[4];
    DWORD vertexShader, pixelShader;
    D3DVertexBuffer *streams[16];
    UINT streamStrides[16];
    float vsConstants[192][4];
    float psConstants[16][4];
    D3DMATRIX transforms[16];
    D3DVIEWPORT8 viewport;
    D3DGAMMARAMP gamma;
    D3DTILE tiles[8];
    float screenOffsetX, screenOffsetY;
    DWORD frame;                        // Swap count
    DWORD drawnVertices;                // vertices submitted (all draw calls)
    DWORD nextShaderHandle;
    DWORD pushBuffer[0x4000];           // BeginPush space
};
static XD3DState s_d3d;

// D3D's globals live at their Xbox addresses (absolute symbols, tools/portdata.py; addresses of D3D__RenderState,
// D3D__TextureState and D3D__DirtyFlags from config/symbols.csv), shared with the game's names for them.
extern "C" D3DDevice *D3D__pDevice;   // 0x0035FB48 (the game reads it as g_pD3DDevice: src/render/render_006.cpp)

// The device object: game code reads a few of D3D's private fields (the active resources at +0xF98, the
// render target +0x1A04, the back buffer +0x1A14, the push-buffer fence +0x1DC0), so it is the Xbox device
// context (zeroed .bss in the XBE) with those slots kept current.
extern "C" unsigned char D3D__DeviceContext[0x24A8];   // 0x0035D6A0 (up to D3D__pDevice)
#define s_device D3D__DeviceContext

static void SyncDeviceFields()
{
    *(D3DSurface **)(s_device + 0x1A04) = s_d3d.renderTarget;
    *(D3DSurface **)(s_device + 0x1A14) = &s_d3d.backBuffer;
}

// ---- Direct3D ----
static const struct { UINT w, h; } kModes[] = {{640, 480}, {720, 480}};
static const DWORD kModeFlags[] = {0x20, 0x120, 0x30, 0x130, 0x40, 0x140, 0x50, 0x150};
static const D3DFORMAT kModeFormats[] = {D3DFMT_LIN_A8R8G8B8, D3DFMT_LIN_X8R8G8B8, D3DFMT_LIN_R5G6B5,
                                         D3DFMT_LIN_X1R5G5B5};
static const UINT kModeCount = 2 * 8 * 4;

extern "C" void *WINAPI Direct3DCreate8(UINT) { return (void *)&s_d3d; }
extern "C" UINT WINAPI Direct3D_GetAdapterModeCount(UINT) { return kModeCount; }
extern "C" HRESULT WINAPI Direct3D_EnumAdapterModes(UINT, UINT mode, D3DDISPLAYMODE *out)
{
    if (mode >= kModeCount)
        return E_FAIL;
    out->Width = kModes[mode / 32].w;
    out->Height = kModes[mode / 32].h;
    out->Flags = kModeFlags[(mode / 4) % 8];
    out->Format = kModeFormats[mode % 4];
    out->RefreshRate = 60;
    return S_OK;
}

extern "C" HRESULT WINAPI Direct3D_CreateDevice(UINT, DWORD, void *, DWORD, D3DPRESENT_PARAMETERS *pp,
                                                D3DDevice **out)
{
    s_d3d.present = *pp;
    UINT w = pp->BackBufferWidth, h = pp->BackBufferHeight;
    DWORD pitch = (w * BitsPerPixel(pp->BackBufferFormat) / 8 + 63) & ~63u;
    SetPixelHeader(&s_d3d.backBuffer, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, pp->BackBufferFormat,
                   AllocMemory(pitch * h), pitch);
    s_d3d.backBuffer.Parent = 0;
    D3DFORMAT zf = pp->EnableAutoDepthStencil ? pp->AutoDepthStencilFormat : D3DFMT_LIN_D24S8;
    DWORD zpitch = (w * BitsPerPixel(zf) / 8 + 63) & ~63u;
    SetPixelHeader(&s_d3d.depthBuffer, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, zf,
                   AllocMemory(zpitch * h), zpitch);
    s_d3d.depthBuffer.Parent = 0;
    s_d3d.renderTarget = &s_d3d.backBuffer;
    s_d3d.depthStencil = &s_d3d.depthBuffer;
    s_d3d.viewport.X = s_d3d.viewport.Y = 0;
    s_d3d.viewport.Width = w;
    s_d3d.viewport.Height = h;
    s_d3d.viewport.MinZ = 0.0f;
    s_d3d.viewport.MaxZ = 1.0f;
    s_d3d.nextShaderHandle = 1;
    D3D__pDevice = (D3DDevice *)s_device;
    SyncDeviceFields();
    *out = (D3DDevice *)s_device;
    fprintf(stderr, "b3port: headless D3D device %ux%u format 0x%X depth 0x%X\n", w, h,
            (unsigned)pp->BackBufferFormat, (unsigned)zf);
    return S_OK;
}

extern "C" ULONG WINAPI D3DDevice_Release() { return 0; }

// ---- resources ----
extern "C" ULONG WINAPI D3DResource_AddRef(D3DResource *r) { return ++r->Common & D3DCOMMON_REFCOUNT_MASK; }
void __cdecl D3D_DestroyResource(D3DResource *r)   // the game declares it with C++ linkage
{
    // headers the port allocated (D3DCREATED) are freed with their memory; game-owned headers only lose Data
    if ((r->Common & D3DCOMMON_D3DCREATED) && r != &s_d3d.backBuffer && r != &s_d3d.depthBuffer) {
        DWORD type = r->Common & 0x70000;
        if (!(type == D3DCOMMON_TYPE_SURFACE && ((D3DSurface *)r)->Parent))   // a level shares its texture's memory
            FreeMemory(r->Data);
        free(r);
    }
}
extern "C" ULONG WINAPI D3DResource_Release(D3DResource *r)
{
    if (!r)
        return 0;
    DWORD count = r->Common & D3DCOMMON_REFCOUNT_MASK;
    if (count <= 1) {
        if (r == &s_d3d.backBuffer || r == &s_d3d.depthBuffer)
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

static D3DTexture *NewTexture(UINT w, UINT h, UINT levels, D3DFORMAT fmt, DWORD type)
{
    if (!levels) {
        levels = 1;
        for (UINT s = w > h ? w : h; s > 1; s >>= 1)
            levels++;
    }
    D3DTexture *t = (D3DTexture *)calloc(1, sizeof(D3DTexture));
    DWORD bytes = IsLinear(fmt) ? ((w * BitsPerPixel(fmt) / 8 + 63) & ~63u) * h : TextureBytes(fmt, w, h, levels);
    SetPixelHeader(t, type | D3DCOMMON_D3DCREATED, w, h, levels, fmt, AllocMemory(bytes), 0);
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
        DWORD bytes = TextureBytes(FormatOf(t), w, h, (t->Format >> 16) & 0xF) * 6;
        FreeMemory(t->Data);
        t->Data = AllocMemory(bytes);
    }
    (void)depth;
    return t;
}
extern "C" D3DSurface *WINAPI D3DDevice_CreateSurface2(DWORD w, DWORD h, DWORD, D3DFORMAT fmt)
{
    D3DSurface *s = (D3DSurface *)calloc(1, sizeof(D3DSurface));
    DWORD pitch = (w * BitsPerPixel(fmt) / 8 + 63) & ~63u;
    SetPixelHeader(s, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, fmt,
                   AllocMemory(pitch * h), pitch);
    return s;
}
extern "C" D3DVertexBuffer *WINAPI D3DDevice_CreateVertexBuffer2(UINT length)
{
    D3DVertexBuffer *vb = (D3DVertexBuffer *)calloc(1, sizeof(D3DVertexBuffer));
    vb->Common = D3DCOMMON_TYPE_VERTEXBUFFER | D3DCOMMON_D3DCREATED | 1;
    vb->Data = AllocMemory(length);
    return vb;
}

// Byte offset of a level / face inside a texture's memory.
static DWORD LevelOffset(D3DPixelContainer *t, UINT level, UINT face, DWORD *w, DWORD *h)
{
    DWORD fmt = FormatOf(t), lw = WidthOf(t), lh = HeightOf(t), levels = (t->Format >> 16) & 0xF;
    DWORD off = face * TextureBytes(fmt, lw, lh, levels);
    for (UINT l = 0; l < level; l++) {
        off += LevelBytes(fmt, lw, lh);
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
    DWORD fmt = FormatOf(t);
    SetPixelHeader(s, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, (D3DFORMAT)fmt, t->Data + off,
                   IsLinear(fmt) ? PitchOf(t) : 0);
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
    d->Format = (D3DFORMAT)FormatOf(p);
    d->Type = (D3DRESOURCETYPE)type;
    d->Usage = 0;
    d->Width = w;
    d->Height = h;
    d->Size = IsLinear(FormatOf(p)) ? PitchOf(p) * h : LevelBytes(FormatOf(p), w, h);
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
    Describe(this, WidthOf(this), HeightOf(this), 1 /*D3DRTYPE_SURFACE*/, d);
    return S_OK;
}
extern "C" HRESULT WINAPI D3DTexture_LockRect(D3DTexture *t, UINT level, D3DLOCKED_RECT *lr, CONST RECT *, DWORD)
{
    DWORD w, h, off = LevelOffset(t, level, 0, &w, &h);
    lr->pBits = Mem(t->Data + off);
    lr->Pitch = IsLinear(FormatOf(t)) ? PitchOf(t) : w * BitsPerPixel(FormatOf(t)) / 8;
    return S_OK;
}
extern "C" void WINAPI D3DSurface_LockRect(D3DSurface *s, D3DLOCKED_RECT *lr, CONST RECT *, DWORD)
{
    lr->pBits = Mem(s->Data);
    lr->Pitch = PitchOf(s);
}
extern "C" HRESULT WINAPI D3DVertexBuffer_Lock(D3DVertexBuffer *vb, UINT offset, UINT, BYTE **out, DWORD)
{
    *out = Mem(vb->Data) + offset;
    return S_OK;
}

// ---- render targets and surfaces ----
extern "C" D3DSurface *WINAPI D3DDevice_GetRenderTarget2()
{
    D3DResource_AddRef(s_d3d.renderTarget);
    return s_d3d.renderTarget;
}
extern "C" HRESULT WINAPI D3DDevice_GetRenderTarget(D3DSurface **out)
{
    *out = D3DDevice_GetRenderTarget2();
    return S_OK;
}
extern "C" D3DSurface *WINAPI D3DDevice_GetDepthStencilSurface2()
{
    if (s_d3d.depthStencil)
        D3DResource_AddRef(s_d3d.depthStencil);
    return s_d3d.depthStencil;
}
extern "C" HRESULT WINAPI D3DDevice_GetDepthStencilSurface(D3DSurface **out)
{
    *out = D3DDevice_GetDepthStencilSurface2();
    return *out ? S_OK : E_FAIL;
}
extern "C" D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT)
{
    D3DResource_AddRef(&s_d3d.backBuffer);
    return &s_d3d.backBuffer;
}
extern "C" void WINAPI D3DDevice_SetRenderTarget(D3DSurface *rt, D3DSurface *z)
{
    if (rt)
        s_d3d.renderTarget = rt;
    s_d3d.depthStencil = z;
    SyncDeviceFields();
}
extern "C" void WINAPI D3DDevice_SetRenderTargetFast(D3DSurface *rt, D3DSurface *z, DWORD)
{
    D3DDevice_SetRenderTarget(rt, z);
}
extern "C" void WINAPI D3DDevice_SetTile(DWORD index, CONST D3DTILE *tile)
{
    if (index < 8) {
        if (tile)
            s_d3d.tiles[index] = *tile;
        else
            memset(&s_d3d.tiles[index], 0, sizeof(D3DTILE));
    }
}
extern "C" void WINAPI D3DDevice_Clear(DWORD, CONST D3DRECT *, DWORD, D3DCOLOR, float, DWORD) {}
extern "C" DWORD WINAPI D3DDevice_Swap(DWORD)
{
    s_d3d.frame++;
    // progress for headless runs: the first frames, then every 300th, with what was drawn since the last report
    if (s_d3d.frame <= 3 || s_d3d.frame % 300 == 0) {
        fprintf(stderr, "b3port: frame %lu (%lu vertices drawn so far)\n", (unsigned long)s_d3d.frame,
                (unsigned long)s_d3d.drawnVertices);
        fflush(stderr);
    }
    return s_d3d.frame;
}
extern "C" void WINAPI D3DDevice_SetGammaRamp(DWORD, CONST D3DGAMMARAMP *ramp) { s_d3d.gamma = *ramp; }

// ---- state ----
extern "C" void WINAPI D3DDevice_SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    if ((DWORD)state < 0xA6)
        D3D__RenderState[state] = value;
}
extern "C" void WINAPI D3DDevice_SetRenderStateNotInline(D3DRENDERSTATETYPE state, DWORD value)
{
    D3DDevice_SetRenderState(state, value);
}
extern "C" void WINAPI D3DDevice_SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    if (stage < 4 && (DWORD)type < 32)
        D3D__TextureState[stage][type] = value;
}
extern "C" void WINAPI D3DDevice_SetTextureStageStateNotInline(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    D3DDevice_SetTextureStageState(stage, type, value);
}
extern "C" void WINAPI D3DDevice_SetTexture(DWORD stage, D3DBaseTexture *t)
{
    if (stage < 4)
        s_d3d.textures[stage] = t;
}
extern "C" void WINAPI D3DDevice_SetPalette(DWORD stage, D3DPalette *p)
{
    if (stage < 4)
        s_d3d.palettes[stage] = p;
}
extern "C" void WINAPI D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE state, CONST D3DMATRIX *m)
{
    if ((DWORD)state < 16)
        s_d3d.transforms[state] = *m;
}
extern "C" void WINAPI D3DDevice_GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *m)
{
    if ((DWORD)state < 16)
        *m = s_d3d.transforms[state];
}
extern "C" void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *vp) { s_d3d.viewport = *vp; }
extern "C" void WINAPI D3DDevice_GetViewport(D3DVIEWPORT8 *vp) { *vp = s_d3d.viewport; }
extern "C" void WINAPI D3DDevice_SetScissors(DWORD, BOOL, CONST D3DRECT *) {}
extern "C" void WINAPI D3DDevice_SetScreenSpaceOffset(float x, float y)
{
    s_d3d.screenOffsetX = x;
    s_d3d.screenOffsetY = y;
}
extern "C" void WINAPI D3DDevice_GetScreenSpaceOffset(float *x, float *y)
{
    *x = s_d3d.screenOffsetX;
    *y = s_d3d.screenOffsetY;
}
extern "C" void WINAPI D3DDevice_SetStreamSource(UINT n, D3DVertexBuffer *vb, UINT stride)
{
    if (n < 16) {
        s_d3d.streams[n] = vb;
        s_d3d.streamStrides[n] = stride;
    }
}

// ---- shaders and constants ----
extern "C" HRESULT WINAPI D3DDevice_CreateVertexShader(CONST DWORD *, CONST DWORD *, DWORD *handle, DWORD)
{
    *handle = (s_d3d.nextShaderHandle++ << 1) | 1;   // odd: a programmable shader handle (even ones are FVFs)
    return S_OK;
}
extern "C" void WINAPI D3DDevice_DeleteVertexShader(DWORD) {}
extern "C" void WINAPI D3DDevice_CreatePixelShader(CONST D3DPIXELSHADERDEF *, DWORD *handle)
{
    *handle = s_d3d.nextShaderHandle++ << 1;
}
extern "C" void WINAPI D3DDevice_SetVertexShader(DWORD h) { s_d3d.vertexShader = h; }
extern "C" void WINAPI D3DDevice_SetPixelShader(DWORD h) { s_d3d.pixelShader = h; }
static void VSConst(INT reg, CONST void *data, DWORD count)
{
    reg += 96;   // the public range -96..95 starts at hardware register 0
    if (reg >= 0 && reg + (INT)count <= 192)
        memcpy(s_d3d.vsConstants[reg], data, count * 16);
}
extern "C" void WINAPI D3DDevice_SetVertexShaderConstant(INT reg, CONST void *data, DWORD count) { VSConst(reg, data, count); }
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data) { VSConst(reg, data, 1); }
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data) { VSConst(reg, data, 4); }
extern "C" void __fastcall D3DDevice_SetVertexShaderConstantNotInlineFast(INT reg, CONST void *data, DWORD count)
{
    VSConst(reg - 96, data, count);   // raw hardware register
}
void __fastcall D3D_SetVSConstNotInlineFast(int reg, const void *data, int count) { VSConst(reg - 96, data, count); }
extern "C" void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    if (reg + count <= 16)
        memcpy(s_d3d.psConstants[reg], data, count * 16);
}

// ---- drawing (nothing is drawn) ----
extern "C" void WINAPI D3DDevice_Begin(D3DPRIMITIVETYPE) {}
extern "C" void WINAPI D3DDevice_End() {}
extern "C" void WINAPI D3DDevice_SetVertexData2f(INT, float, float) {}
extern "C" void WINAPI D3DDevice_SetVertexData4f(INT, float, float, float, float) {}
extern "C" void WINAPI D3DDevice_SetVertexDataColor(INT, D3DCOLOR) {}
extern "C" void WINAPI D3DDevice_DrawVertices(D3DPRIMITIVETYPE, UINT, UINT count) { s_d3d.drawnVertices += count; }
extern "C" void WINAPI D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE, UINT count, CONST WORD *)
{
    s_d3d.drawnVertices += count;
}
extern "C" void WINAPI D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE, UINT count, CONST void *, UINT)
{
    s_d3d.drawnVertices += count;
}
extern "C" DWORD *WINAPI D3DDevice_BeginPush(DWORD count)
{
    if (count > sizeof(s_d3d.pushBuffer) / 4) {
        fprintf(stderr, "b3port: headless D3D: BeginPush(%u) is larger than the scratch buffer\n", (unsigned)count);
        abort();
    }
    return s_d3d.pushBuffer;
}
extern "C" void WINAPI D3DDevice_EndPush(DWORD *) {}
extern "C" void WINAPI D3DDevice_BeginVisibilityTest() {}
extern "C" HRESULT WINAPI D3DDevice_EndVisibilityTest(DWORD) { return S_OK; }
extern "C" HRESULT WINAPI D3DDevice_GetVisibilityTestResult(DWORD, UINT *result, ULONGLONG *stamp)
{
    if (result)
        *result = 0;
    if (stamp)
        *stamp = 0;
    return S_OK;
}

// ---- XG (xgraphics.h) ----
extern "C" DWORD WINAPI XGSetSurfaceHeader(UINT w, UINT h, D3DFORMAT fmt, D3DSurface *s, UINT data, UINT pitch)
{
    SetPixelHeader(s, D3DCOMMON_TYPE_SURFACE, w, h, 1, fmt, data, pitch);
    s->Parent = 0;
    return sizeof(D3DSurface);
}
extern "C" VOID WINAPI XGSetPaletteHeader(DWORD size, D3DPalette *p, UINT data)
{
    p->Common = D3DCOMMON_TYPE_PALETTE | 1 | (size << 30);   // D3DPALETTE_COMMON_PALETTESIZE in bits 30-31
    p->Data = data;
}
extern "C" DWORD WINAPI XGSetTextureHeader(UINT w, UINT h, UINT levels, DWORD, D3DFORMAT fmt, D3DPOOL,
                                           D3DTexture *t, UINT data, UINT pitch)
{
    SetPixelHeader(t, D3DCOMMON_TYPE_TEXTURE, w, h, levels, fmt, data, pitch);
    return sizeof(D3DTexture);
}
