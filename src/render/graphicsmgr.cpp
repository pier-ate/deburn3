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
// Allocates write-combined memory for a render target surface and covers it with tile register
// `tileIndex`, with the height rounded up to 16 lines and the size to the tile alignment.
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

// FUNCTION: 0x0003d690 ?OpenRenderWare@CGraphicsManager@@QAEXXZ (MATCH: PAL_60Hz set keeps 60 Hz, and the PAL arms share one
// Brings RenderWare up in the video mode the console is set to (PAL50/PAL60/NTSC, 480p HDTV,
// widescreen), then clears and swaps the first two frames to blank the screen.
void CGraphicsManager::OpenRenderWare()
{
    m_bitsPerPixel = 32;
    m_width = 640;
    m_height = 480;
    m_displayWidth = 640;
    m_displayHeight = 480;
    g_pal50Hz = m_pal50 = false;
    g_45B9B8 = 0;
    m_9b0 = 0;
    m_9b4 = 0;
    m_9b8 = 16;
    m_9a8 = 640;
    m_9ac = 448;
    RwEngineInit(NULL, 1, 0x4000);
    RwEngineFunc_1DD310(0);
    RwEngineFunc_1ED200();
    RwXbVideoMode videoMode;
    RwXbStartParams startParams;
    RwEngineOpen(&videoMode);
    startParams.mode = &videoMode;
    videoMode.flags = 0x100;
    if (m_widescreen) {
        videoMode.flags = 0x110;
    }
    if (XC_VIDEO_STANDARD_PAL_I == XGetVideoStandard()) {
        if (XGetVideoFlags() & XC_VIDEO_FLAGS_PAL_60Hz) {
            videoMode.refreshRate = 60;
        } else {
            m_pal50 = true;
            m_displayHeight = 480;
            videoMode.refreshRate = 50;
            g_pal50Hz = true;
        }
        videoMode.flags |= 0x20;
    } else {
        if (!((XGetAVPack() == XC_AV_PACK_HDTV) && (XGetVideoFlags() & XC_VIDEO_FLAGS_HDTV_480p))) {
            videoMode.flags |= 0x20;
        } else {
            videoMode.flags |= 0x40;
            g_45B9B8 = 1;
        }
        videoMode.refreshRate = 60;
    }
    videoMode.backBufferCount = 1;
    videoMode.width = m_displayWidth;
    videoMode.height = m_displayHeight;
    videoMode.format = 0x12;
    videoMode.depthFormat = 0x2E;
    videoMode.multiSample = 0x11;
    videoMode.interval = 1;
    RwEngineFunc_1DB150(&startParams);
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

// FUNCTION: 0x0003d890
// Creates the manager's off-screen targets: the tiled 640x480 target and three reduced linear
// ones, then four R5G6B5 textures (256, 128, 64, 32) with their level-0 surfaces as render
// targets (the out-pointer D3D8 API; d3d8ltcg.lib's CreateTexture / GetSurfaceLevel are inlined here).
void __stdcall CreateBlurTargets(CGraphicsManager *gm)
{
    CreateTiledSurface(2, (D3DSurface *)gm->m_blurSurfaces[0], 640, 480, D3DFMT_LIN_A8R8G8B8);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[1], 320, 240, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[2], 160, 120, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[3], 160, 120, D3DFMT_LIN_R5G6B5);

    for (int level = 0; level < 4; level++) {
        D3DDevice_CreateTexture(g_blurTextureSizes[level], g_blurTextureSizes[level], 1, 0, D3DFMT_R5G6B5, 0,
                                &gm->m_blurTextures[level]);
        D3DTexture_GetSurfaceLevel(gm->m_blurTextures[level], 0, &gm->m_renderTargets[level]);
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

// CLock::TryAcquire (0x18BB0) as the game inlines it here (and at 0x13526D in soundmgr).
static __forceinline int TryAcquireInline(CLock &lock, int id)
{
    if (lock.owner >= 0 && lock.owner != id)
        return 0;
    if (lock.busy != 0)
        return 0;
    lock.busy = -1;
    return lock.value;
}

// CPackedTable::Fixup (0x1BEEF0) expanded in place: the game does this for the second and third image and calls
// Fixup for the first.
static __forceinline void FixupInline(CPackedTable *t)
{
    t->m_entries = (SPackedEntry *)((char *)t->m_entries + (int)t);
    for (int i = 0; i < t->m_count; i++)
        t->m_entries[i].m_data += (int)t;
}

// Copies one packed image to `dst`, fixes up both tables and registers the resources (all inlined in 0x3C8A0).
// The game calls Fixup out of line for the first image and expands it for the other two (the compiler's per-site
// choice); w35's per-site flag that reproduced it (497) is not kept as implausible source: Fixup expanded at every
// site scores 696 (h11b; 759 with a named copy of dst), called at every site 863 (w35, with that copy).
static __forceinline void CopyResourceImage(const SResourceImage &img, char *&dst)
{
    CPackedTable *src = img.table;
    memcpy(dst, src, img.size);
    FixupInline(src);
    FixupInline((CPackedTable *)dst);
    for (int i = 0; i < src->m_count; i++)
        D3DResource_Register((D3DResource *)src->m_entries[i].m_data, ((CPackedTable *)dst)->m_entries[i].m_data);
    dst += img.size;
}

#define GM_FIELD(off) (reinterpret_cast<DWORD *>(reinterpret_cast<char *>(this) + (off)))
#define GM_VS(decl, fn, off) D3DDevice_CreateVertexShader(decl, fn, GM_FIELD(off), 0)
#define GM_PS(def, off) D3DDevice_CreatePixelShader(&def, GM_FIELD(off))

// FUNCTION: 0x0003c8a0 (NONMATCHING h11b 759 -> 696: `dst` used directly, no named copy; `target` before the raster store. With
//   the first image in a helper of its own that CALLS Fixup (separate copy of CopyResourceImage, not kept) 420, and then every
//   row left comes from `this`: ours homes it in EBP, and a parameter homed in EBP stays on the stack; the game has it in EBX.
//   The constant 1 of the 27 inlined CreatePixelShader (2 stores each) and the image source outrank it for EBX: one store less
//   per create in a scratch copy puts `this` in EAX / EBX. No effect: shader block, image block as inline members, typed fields,
//   a gm local, one GM_PS helper, -inlT 48..90. An `inline` Fixup is expanded at all six sites from -inlT 63 up, never mixed. w35: harness 1203 -> 759 (497 with a per-site call-or-expand flag for Fixup, not kept; see CopyResourceImage). Left: `this` is on the stack in
//   ours (`push ebx; push ebp; mov ebp,[esp+0xc]; ... ret 4`), EAX in the game (`push ecx; push ebx..; mov ebx,eax`), which
//   renames every register and makes the last call a call instead of the game's `jmp Reset2DRenderState`. Same in the
//   whole-program link (relink of ltcgfull_g22: 480). The `this` home flips with the BODY: the shader block alone (50 creates)
//   or the image block + a third site gives the stack form, the body without the shader block and with <= 2 images keeps EAX.
//   Tried without effect on it: no first store, no lock, `block` by value / by reference, Fixup call vs inline at every site,
//   third image unconditional, a dummy volatile local, ALIGN_NEED InitBlurEffects stand-in + ALIGN_PROVIDER caller (harness/
//   render/graphicsmgr.align.cpp). Also left: the `movzx eax,al; and eax,1; cmp eax,1; sete al` widescreen flag (ours `and al,1;
//   dec al; neg al; sbb al,al; inc al`; a BYTE cast / local does not change it), CRenderTarget::CreateFromRasters 0x1C8CF0 and
//   InitCubeProbe 0x40B90 are opaque cdecl in the harness (game: EBX/ESI/EDI register conventions).)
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

    char *block = (char *)TryAcquireInline(g_resourceLock, g_localOwnerId);
    CopyResourceImage(g_resourceImages[0], block);
    CopyResourceImage(g_resourceImages[2], block);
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
    CRenderTarget *target = (CRenderTarget *)GM_FIELD(0x8F0);
    *(void **)((char *)raster + g_rasterExtOffset) = m_blurSurfaces[0];
    target->CreateFromRasters(raster, zRaster);
    target->m_90 = 1.0f;

    for (int i = 0; i < 256; i++) {
        // math.h's inline powf: the exponent is (double)0.95f (.rdata 0x3B20F8 = 0.949999988), not 0.95 (f25a)
        BYTE v = (BYTE)(int)(powf(i * (1.0f / 255.0f), 0.95f) * 255.0f);
        g_gammaRamp.red[i] = v;
        g_gammaRamp.green[i] = v;
        g_gammaRamp.blue[i] = v;
    }
    D3DDevice_SetGammaRamp(D3DSGR_NO_CALIBRATION, &g_gammaRamp);
    Reset2DRenderState();
}
