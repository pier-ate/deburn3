// graphicsmgr (config/tu_split.csv tu 75, 0x3C8A0-0x3D9E0, .CRT$XCU segment 69).
// CGraphicsManager (include/render/graphicsmgr.h): RenderWare/D3D start-up, shaders and the
// manager's own render targets.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <xgraphics.h>
#include "render/graphicsmgr.h"
#include "input/options.h"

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

// RenderWare engine start-up calls (rwcore.h has no declarations for these yet; RW is plain cdecl).
extern "C" {
int  RwEngineInit(void *memFuncs, unsigned flags, unsigned resArenaSize);   // 0x1DB200
void RwEngineFunc_1DD310(int arg);                                          // 0x1DD310
void RwEngineFunc_1ED200();                                                 // 0x1ED200
int  RwEngineOpen(void *openParams);                                        // 0x1DD490
int  RwEngineFunc_1DB150(void *startParams);                                // 0x1DB150
int  RwEngineStart();                                                       // 0x1DACF0
void RwEngineFunc_1DADC0();                                                 // 0x1DADC0
void RwEngineFunc_1DAE20();                                                 // 0x1DAE20
}

// The video mode the engine is started with (0x28 bytes on the stack).
struct RwXbVideoMode
{
    int   width, height;
    int   format;           // D3DFMT_LIN_A8R8G8B8
    int   backBufferCount;
    int   multiSample;      // D3DMULTISAMPLE_NONE
    int   unused;
    int   depthFormat;      // D3DFMT_LIN_D24S8
    DWORD flags;            // D3DPRESENTFLAG_*
    int   refreshRate;
    int   interval;
};

struct RwXbStartParams
{
    RwXbVideoMode *mode;
};

// FUNCTION: 0x0003d690 ?OpenRenderWare@CGraphicsManager@@QAEXXZ (NONMATCHING the game keeps the constant 0 in EBX (cmp al,bl / push ebx / byte stores) and ours picks 1 (EBX=1, test al,al, immediate 0 stores); the inlined GetDepthStencilSurface2 uses cmp ecx,ebx in the game and test ecx,ecx here; PAL arms laid out the other way round; tried: ternary vs if for flags, refresh/flags order, mode field store orders, AV-pack compare form, stdcall Clear/Swap stand-ins, forceinline GetDepthStencilSurface2 stand-in)
// Brings RenderWare up in the video mode the console is set to (this in ESI), then clears and
// swaps the first two frames.
void CGraphicsManager::OpenRenderWare()
{
    m_bitsPerPixel = 32;
    m_width = 640;
    m_height = 480;
    m_displayWidth = 640;
    m_displayHeight = 480;
    m_pal50 = false;
    g_pal50Hz = false;
    g_45B9B8 = 0;
    m_9b0 = 0;
    m_9b4 = 0;
    m_9b8 = 16;
    m_9a8 = 640;
    m_9ac = 448;

    RwEngineInit(NULL, 1, 0x4000);
    RwEngineFunc_1DD310(0);
    RwEngineFunc_1ED200();
    RwXbVideoMode mode;
    RwXbStartParams start;
    RwEngineOpen(&mode);
    start.mode = &mode;

    mode.flags = 0x100;
    if (m_widescreen)
        mode.flags = 0x110;
    if (XGetVideoStandard() == XC_VIDEO_STANDARD_PAL_I) {
        if (XGetVideoFlags() & XC_VIDEO_FLAGS_PAL_60Hz) {
            mode.flags |= 0x20;
            mode.refreshRate = 60;
        } else {
            m_pal50 = true;
            m_displayHeight = 480;
            mode.refreshRate = 50;
            g_pal50Hz = true;
            mode.flags |= 0x20;
        }
    } else {
        if (XGetAVPack() == XC_AV_PACK_HDTV && (XGetVideoFlags() & XC_VIDEO_FLAGS_HDTV_480p)) {
            mode.flags |= 0x40;
            g_45B9B8 = 1;
        } else {
            mode.flags |= 0x20;
        }
        mode.refreshRate = 60;
    }
    mode.width = m_displayWidth;
    mode.height = m_displayHeight;
    mode.format = 0x12;
    mode.backBufferCount = 1;
    mode.multiSample = 0x11;
    mode.depthFormat = 0x2E;
    mode.interval = 1;
    RwEngineFunc_1DB150(&start);

    if (!RwEngineStart()) {
        RwEngineFunc_1DADC0();
        RwEngineFunc_1DAE20();
        return;
    }
    m_bootDepthStencil = D3DDevice_GetDepthStencilSurface2();
    D3DDevice_Clear(0, NULL, 0xF0, 0, 0.0f, 0);
    D3DDevice_Swap(0);
    D3DDevice_Clear(0, NULL, 0xF0, 0, 0.0f, 0);
    D3DDevice_Swap(0);
}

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

// ---- CGraphicsManager::Construct (0x3C8A0) -------------------------------------------------------------------
#include "cg1/spheretree.h"             // CPackedTable
#include "game/locks.h"                 // CLock
#include "cg1/rendertarget.h"           // CRenderTarget
#include <math.h>

struct SCubeProbe;
void __stdcall InitBlurEffects(CGraphicsManager *gm);   // 0x2EF90 (render/radialblur.h)
void __stdcall InitCubeProbe(SCubeProbe *probe);         // 0x40B90 (render/water.h)
void Reset2DRenderState();                               // 0x1BF760 (cg1/twod.h, which clashes with <xtl.h>)

// The three packed shader/resource images linked into .data: {packed table, byte size, ?}. Construct copies
// them, back to back, into the block of the lock at 0x3FA64C and registers each resource header of the
// .data copy against the data of the copied one.
struct SResourceImage
{
    CPackedTable *table;
    unsigned      size;
    void         *m_08;
};
extern SResourceImage g_resourceImages[3];               // 0x003E7B9C
extern CLock          g_resourceLock;                    // 0x003FA64C (value = the resource block)
extern int            g_localOwnerId;                    // 0x003FA644
extern int            g_rasterExtOffset;                 // 0x00759288 RwRaster plugin offset of the target link
extern D3DGAMMARAMP   g_gammaRamp;                       // 0x0045D1A8

// Vertex shader declarations (.rdata) and microcode / pixel shader definitions (.data).
extern const DWORD g_vsDecl387558[], g_vsDecl38756C[], g_vsDecl38758C[], g_vsDecl3875A4[], g_vsDecl3875BC[],
                   g_vsDecl3875D4[], g_vsDecl3875E8[], g_vsDecl3875F8[], g_vsDecl387604[], g_vsDecl387614[],
                   g_vsDecl38762C[], g_vsDecl387640[], g_vsDecl387658[], g_vsDecl387674[], g_vsDecl38768C[],
                   g_vsDecl3876A0[], g_vsDecl3876AC[];
extern const DWORD g_vs3E7D58[], g_vs3E7F60[], g_vs3E8828[], g_vs3E88C0[], g_vs3E89E8[], g_vs3E8B10[],
                   g_vs3E92A8[], g_vs3E9360[], g_vs3E96B8[], g_vs3E9760[], g_vs3EA338[], g_vs3EA4D0[],
                   g_vs3EA678[], g_vs3E99B8[], g_vs3E9A50[], g_vs3E9D70[], g_vs3E9BF8[], g_vs3E9F98[],
                   g_vs3E9FF0[], g_vs3EA034[], g_vs3EA7F0[], g_vs3EAB38[], g_vs3EAC80[];
extern const D3DPIXELSHADERDEF g_ps3E8288, g_ps3E8378, g_ps3E8468, g_ps3E8648, g_ps3E8738, g_ps3E8558,
                   g_ps3E8D08, g_ps3E8DF8, g_ps3E8EE8, g_ps3E8FD8, g_ps3E90C8, g_ps3E91B8, g_ps3E93E8,
                   g_ps3E94D8, g_ps3E95C8, g_ps3E97D8, g_ps3E98C8, g_ps3EA3E0, g_ps3EA588, g_ps3EA700,
                   g_ps3E9B08, g_ps3E9DB8, g_ps3E9C80, g_ps3E9EA8, g_ps3EA068, g_ps3EA158, g_ps3EA248,
                   g_ps3EA868, g_ps3EA958, g_ps3EAA48, g_ps3EAB90;

// Copies one packed image to `dst`, fixes up both tables and registers the resources (all inlined in 0x3C8A0).
static inline void CopyResourceImage(const SResourceImage &img, char *dst)
{
    CPackedTable *src = img.table;
    CPackedTable *copy = (CPackedTable *)dst;
    memcpy(copy, src, img.size);
    src->Fixup();
    copy->Fixup();
    for (int i = 0; i < src->m_count; i++)
        D3DResource_Register((D3DResource *)src->m_entries[i].m_data, copy->m_entries[i].m_data);
}

#define GM_FIELD(off) (reinterpret_cast<DWORD *>(reinterpret_cast<char *>(this) + (off)))
#define GM_VS(decl, fn, off) D3DDevice_CreateVertexShader(decl, fn, GM_FIELD(off), 0)
#define GM_PS(def, off) D3DDevice_CreatePixelShader(&def, GM_FIELD(off))

// FUNCTION: 0x0003c8a0 (NONMATCHING MVP draft from the disassembly; not tried for a match)
// Brings up the graphics: RenderWare (OpenRenderWare), the blur targets, the packed shader images, every
// vertex/pixel shader the game uses, the cube probe, the 640x480 frame target, and a 0.95 gamma ramp.
void CGraphicsManager::Construct()
{
    *GM_FIELD(0x3B8) = 0;
    m_widescreen = (XGetVideoFlags() & XC_VIDEO_FLAGS_WIDESCREEN) == XC_VIDEO_FLAGS_WIDESCREEN;
    *GM_FIELD(0x4F8) = 640;
    *GM_FIELD(0x4FC) = 480;
    OpenRenderWare();
    CreateBlurTargets(this);

    char *block = (char *)g_resourceLock.TryAcquire(g_localOwnerId);
    CopyResourceImage(g_resourceImages[0], block);
    block += g_resourceImages[0].size;
    CopyResourceImage(g_resourceImages[2], block);
    block += g_resourceImages[2].size;
    if (g_resourceImages[1].table)
        CopyResourceImage(g_resourceImages[1], block);

    InitBlurEffects(this);
    GM_VS(g_vsDecl387558, g_vs3E7D58, 0x3D0);
    GM_VS(g_vsDecl38756C, g_vs3E7F60, 0x3D4);
    GM_PS(g_ps3E8288, 0x3D8);
    GM_PS(g_ps3E8378, 0x3DC);
    GM_PS(g_ps3E8468, 0x3E0);
    GM_PS(g_ps3E8648, 0x3E8);
    GM_PS(g_ps3E8738, 0x3EC);
    GM_PS(g_ps3E8558, 0x3E4);
    GM_VS(g_vsDecl3875A4, g_vs3E8828, 0x3F0);
    GM_VS(g_vsDecl38758C, g_vs3E88C0, 0x3F4);
    GM_VS(g_vsDecl38758C, g_vs3E89E8, 0x3F8);
    GM_VS(g_vsDecl38758C, g_vs3E8B10, 0x3FC);
    GM_PS(g_ps3E8D08, 0x400);
    GM_PS(g_ps3E8DF8, 0x404);
    GM_PS(g_ps3E8EE8, 0x408);
    GM_PS(g_ps3E8FD8, 0x40C);
    GM_PS(g_ps3E90C8, 0x410);
    GM_PS(g_ps3E91B8, 0x414);
    GM_VS(g_vsDecl3875D4, g_vs3E92A8, 0x420);
    GM_VS(g_vsDecl3875E8, g_vs3E9360, 0x424);
    GM_PS(g_ps3E93E8, 0x428);
    GM_PS(g_ps3E94D8, 0x42C);
    GM_PS(g_ps3E95C8, 0x430);
    GM_VS(g_vsDecl3875F8, g_vs3E96B8, 0x434);
    GM_VS(g_vsDecl387604, g_vs3E9760, 0x438);
    GM_PS(g_ps3E97D8, 0x43C);
    GM_PS(g_ps3E98C8, 0x440);
    GM_VS(g_vsDecl3875A4, g_vs3EA338, 0x460);
    GM_PS(g_ps3EA3E0, 0x464);
    GM_VS(g_vsDecl3875A4, g_vs3EA4D0, 0x468);
    GM_PS(g_ps3EA588, 0x46C);
    GM_VS(g_vsDecl3875BC, g_vs3EA678, 0x418);
    GM_PS(g_ps3EA700, 0x41C);
    GM_VS(g_vsDecl387614, g_vs3E99B8, 0x444);
    GM_VS(g_vsDecl387614, g_vs3E9A50, 0x448);
    GM_PS(g_ps3E9B08, 0x44C);
    GM_VS(g_vsDecl387640, g_vs3E9D70, 0x458);
    GM_PS(g_ps3E9DB8, 0x45C);
    GM_VS(g_vsDecl38762C, g_vs3E9BF8, 0x450);
    GM_PS(g_ps3E9C80, 0x454);
    GM_PS(g_ps3E9EA8, 0x4A4);
    GM_VS(g_vsDecl387658, g_vs3E9F98, 0x48C);
    GM_VS(g_vsDecl387674, g_vs3E9FF0, 0x490);
    GM_VS(g_vsDecl38768C, g_vs3EA034, 0x494);
    GM_PS(g_ps3EA068, 0x498);
    GM_PS(g_ps3EA158, 0x49C);
    GM_PS(g_ps3EA248, 0x4A0);
    GM_VS(g_vsDecl3876A0, g_vs3EA7F0, 0x470);
    GM_PS(g_ps3EA868, 0x474);
    GM_PS(g_ps3EA958, 0x478);
    GM_PS(g_ps3EAA48, 0x480);
    GM_VS(g_vsDecl3876AC, g_vs3EAB38, 0x47C);
    GM_PS(g_ps3EAB90, 0x488);
    GM_VS(g_vsDecl3875A4, g_vs3EAC80, 0x484);

    *GM_FIELD(0x9C4) = 0x900;
    *GM_FIELD(0x9BC) = 0;
    InitCubeProbe((SCubeProbe *)GM_FIELD(0x9D0));
    *GM_FIELD(0x4F0) = 0;
    *GM_FIELD(0x4F4) = 0;
    RwRaster *raster = RwRasterCreate(640, 480, 32, 0x85);
    RwRaster *zRaster = RwRasterCreate(640, 480, 32, 1);
    *(void **)((char *)raster + g_rasterExtOffset) = m_blurSurfaces[0];
    CRenderTarget *target = (CRenderTarget *)GM_FIELD(0x8F0);
    target->CreateFromRasters(raster, zRaster);
    target->m_90 = 1.0f;            // this+0x980

    for (int i = 0; i < 256; i++) {
        BYTE v = (BYTE)(int)(pow((double)i * (1.0f / 255.0f), 0.95) * 255.0f);
        g_gammaRamp.red[i] = v;
        g_gammaRamp.green[i] = v;
        g_gammaRamp.blue[i] = v;
    }
    D3DDevice_SetGammaRamp(D3DSGR_NO_CALIBRATION, &g_gammaRamp);
    Reset2DRenderState();
}

#ifdef B3_MVP
// ---- 0x3E520: the view's bloom texture (MVP draft from the disassembly, mvp_loop37) ----
// Three screen passes, each one big triangle (D3DPT_TRIANGLELIST, 3 vertices of 4/3 texcoord sets),
// written by the original as inline push-buffer SET_VERTEX_DATA2F (attr 9-12 = t0-t3, attr 0 = position):
//   1. scene m_blurSurfaces[0] (+0x890) -> +0x8A8 (320x240): PS +0x498 (0x3EA068) sums 4 taps each minus the
//      threshold c1 = 0.75 (a bright pass), VS +0x48C, half-size scissor;
//   2. +0x8A8 -> +0x8C0 (160x120): PS +0x49C (0x3EA158), vertical taps -2.83/-0.93/+0.93/+2.83 weighted
//      c2..c5 = 0.18/0.42/0.42/0.18, quarter scissor;
//   3. +0x8C0 -> +0x8D8 (160x120): VS +0x490, PS +0x4A0 (0x3EA248), horizontal taps -1.33/0/+1.33 weighted 0.4.
//      Unless `noTrail`, it blends over the previous frame's bloom: ONE + CONSTANTALPHA, alpha = view+8 * 244.
// The view composite 0x3DA90 adds +0x8D8 to the scene with weight view+4 / 2. Restores the scene target.
#include "rw/rwcore.h"
static void Mvp_Tri3(const float (*tc)[4][2], int n, const float (*pos)[2])
{
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    for (int v = 0; v < 3; v++) {
        for (int t = 0; t < n; t++)
            D3DDevice_SetVertexData2f(9 + t, tc[v][t][0], tc[v][t][1]);
        D3DDevice_SetVertexData2f(0, pos[v][0], pos[v][1]);
    }
    D3DDevice_End();
}

static void Mvp_ScaledScissor(const char *gm, float s)
{
    D3DVIEWPORT8 *vp = (D3DVIEWPORT8 *)(gm + 0x600);
    D3DRECT r;
    r.x1 = (LONG)((float)vp->X * s);
    r.y1 = (LONG)((float)vp->Y * s);
    r.x2 = (LONG)((float)vp->Width * s + (float)r.x1);
    r.y2 = (LONG)((float)vp->Height * s + (float)r.y1);
    D3DDevice_SetScissors(1, FALSE, &r);
}

void __stdcall Mvp_RenderWaterView_3E520(CGraphicsManager *mgr, void *view, int flag)
{
    char *gm = (char *)mgr;
    bool noTrail = (unsigned char)flag != 0;
    float c[4][4];
    c[0][0] = c[0][1] = c[0][2] = 0.75f;
    c[0][3] = 0.0f;

    // pass 1: bright pass into +0x8A8
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    Mvp_ScaledScissor(gm, 0.5f);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x93, 0);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 1);
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 4);
        RwXbSetStageState(s, 1, 4);
    }
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 29, 0);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm + 0x890;
    RwXbSetVertexShader(*(RwUInt32 *)(gm + 0x48C));
    RwXbSetPixelShader(*(RwUInt32 *)(gm + 0x498));
    RwXbFlushRenderStates();
    D3DDevice_SetPixelShaderConstant(1, c, 1);
    static const float tc1[3][4][2] = {
        { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { -0.5f, 0.5f }, { 0.5f, 0.5f } },
        { { 2559.5f, -0.5f }, { 2560.5f, -0.5f }, { 2559.5f, 0.5f }, { 2560.5f, 0.5f } },
        { { -0.5f, 1919.5f }, { 0.5f, 1919.5f }, { -0.5f, 1920.5f }, { 0.5f, 1920.5f } } };
    static const float pos1[3][2] = { { 0.0f, 0.0f }, { 1280.0f, 0.0f }, { 0.0f, 960.0f } };
    Mvp_Tri3(tc1, 4, pos1);

    // pass 2: vertical blur into +0x8C0
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8C0), NULL);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 2);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm + 0x8A8;
    RwXbSetPixelShader(*(RwUInt32 *)(gm + 0x49C));
    RwXbFlushRenderStates();
    for (int i = 0; i < 3; i++) {
        c[0][i] = 0.18f;
        c[1][i] = 0.42f;
        c[2][i] = 0.42f;
        c[3][i] = 0.18f;
    }
    c[1][3] = c[2][3] = c[3][3] = 0.0f;
    Mvp_ScaledScissor(gm, 0.25f);
    D3DDevice_SetPixelShaderConstant(2, c, 4);
    static const float tc2[3][4][2] = {
        { { 0.0f, -2.8333333f }, { 0.0f, -0.9285714f }, { 0.0f, 0.9285714f }, { 0.0f, 2.8333333f } },
        { { 1280.0f, -2.8333333f }, { 1280.0f, -0.9285714f }, { 1280.0f, 0.9285714f }, { 1280.0f, 2.8333333f } },
        { { 0.0f, 957.16669f }, { 0.0f, 959.07141f }, { 0.0f, 960.92859f }, { 0.0f, 962.83331f } } };
    static const float pos2[3][2] = { { 0.0f, 0.0f }, { 640.0f, 0.0f }, { 0.0f, 480.0f } };
    Mvp_Tri3(tc2, 4, pos2);

    // pass 3: horizontal blur into +0x8D8, blended over the previous frame's bloom
    RwXbSetVertexShader(*(RwUInt32 *)(gm + 0x490));
    RwXbSetPixelShader(*(RwUInt32 *)(gm + 0x4A0));
    D3DDevice_SetRenderTargetFast((D3DSurface *)(gm + 0x8D8), NULL, 0);
    D3DDevice_SetTexture(0, (D3DBaseTexture *)(gm + 0x8C0));
    D3DDevice_SetTexture(1, (D3DBaseTexture *)(gm + 0x8C0));
    D3DDevice_SetTexture(2, (D3DBaseTexture *)(gm + 0x8C0));
    D3DDevice_SetTexture(3, NULL);
    if (noTrail) {
        RwXbSetRenderState(0x3B, 0);
    } else {
        RwXbSetRenderState(0x3B, 1);
        RwXbSetRenderState(0x3E, 1);                    // SRCBLEND ONE
        RwXbSetRenderState(0x3F, 0x8003);               // DESTBLEND CONSTANTALPHA
        RwXbSetRenderState(0x4B, (RwUInt32)(int)(*(float *)((char *)view + 8) * 244.0f) << 24);
    }
    RwXbFlushRenderStates();
    for (int i = 0; i < 3; i++)
        c[0][i] = c[1][i] = c[2][i] = 0.4f;
    D3DDevice_SetPixelShaderConstant(2, c, 4);
    static const float tc3[3][4][2] = {
        { { -1.3333334f, 0.0f }, { 0.0f, 0.0f }, { 1.3333334f, 0.0f } },
        { { 638.66669f, 0.0f }, { 640.0f, 0.0f }, { 641.33331f, 0.0f } },
        { { -1.3333334f, 480.0f }, { 0.0f, 480.0f }, { 1.3333334f, 480.0f } } };
    static const float pos3[3][2] = { { 0.0f, 0.0f }, { 640.0f, 0.0f }, { 0.0f, 480.0f } };
    Mvp_Tri3(tc3, 3, pos3);

    g_rwXbStageTexture[1] = 0;
    g_rwXbStageTexture[2] = 0;
    g_rwXbStageTexture[3] = 0;
    if (!noTrail) {
        RwXbSetRenderState(0x3E, 0x302);                // SRCALPHA
        RwXbSetRenderState(0x3F, 0x303);                // INVSRCALPHA
    }
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 1);
        RwXbSetStageState(s, 1, 1);
    }
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
}
#endif  // B3_MVP
