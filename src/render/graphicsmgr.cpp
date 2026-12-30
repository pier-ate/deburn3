// CGraphicsManager (include/render/graphicsmgr.h): RenderWare/D3D start-up, shaders and the
// manager's own render targets.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"

const float krGraphicsScale = 0.75f;                                    // no reader is known

#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <xtl.h>
#include <xgraphics.h>
#include "render/graphicsmgr.h"
#include "render/viewrender.h"          // InitCubeProbe
#include "input/options.h"
#include "gamemodes/memorymanagerxbox.h"

// ---- CGraphicsManager::Construct (0x3C8A0) -------------------------------------------------------------------
#include "cg1/spheretree.h"             // CPackedTable
#include "game/memoryblock.h"           // CMemoryBlock
#include "cg1/rendertarget.h"           // CRenderTarget
#include "render/bitmapfonts.h"         // g_fontGlobal, g_fontSmall, g_fontHead
#include <math.h>

// The file's own constants, in the game's order.

// The vertex shader declarations Construct passes to D3D: an array ends with 0xFFFFFFFF.
const DWORD g_vsDeclCar[5] = { 0x20000000, 0x40320000, 0x40160002, 0x40220009, 0xFFFFFFFF }; // 0x00387558
const DWORD g_vsDeclCarSkinned[8] = {                        // 0x0038756C
    0x20000000, 0x40320000, 0x40160002, 0x40220009, 0x20000001, 0x40250004, 0x40440005, 0xFFFFFFFF,
};
const DWORD g_vsDeclTrackTint[6] = {                        // 0x0038758C
    0x20000000, 0x40320000, 0x40160002, 0x40400003, 0x40220009, 0xFFFFFFFF,
};
const DWORD g_vsDeclTrack[6] = {                        // 0x003875A4
    0x20000000, 0x40320000, 0x50010000, 0x40400003, 0x40220009, 0xFFFFFFFF,
};
const DWORD g_vsDeclTrackLine[6] = {                        // 0x003875BC
    0x20000000, 0x40320000, 0x50010000, 0x40400003, 0x50020000, 0xFFFFFFFF,
};
const DWORD g_vsDeclTrackKind9[5] = { 0x20000000, 0x40320000, 0x40160002, 0x40220009, 0xFFFFFFFF }; // 0x003875D4
const DWORD g_vsDeclTrackKind8[4] = { 0x20000000, 0x40320000, 0x40220009, 0xFFFFFFFF };             // 0x003875E8
const DWORD g_vsDeclUnused[3] = { 0x20000000, 0x40320000, 0xFFFFFFFF };                         // 0x003875F8
const DWORD g_vsDeclBlobShadow[4] = { 0x20000000, 0x40320000, 0x40220009, 0xFFFFFFFF };             // 0x00387604
const DWORD g_vsDeclSkyDome[6] = {                        // 0x00387614
    0x20000000, 0x40320000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};
// B is for the sun itself (m_sunVS), A for the test how much of it is seen (m_sunTestVS).
const DWORD g_vsDeclFlareB[5] = { 0x20000000, 0x40320000, 0x40400003, 0x40220009, 0xFFFFFFFF }; // 0x0038762C
const DWORD g_vsDeclFlareA[6] = {                        // 0x00387640
    0x20000000, 0x40420000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};
const DWORD g_vsDeclBloomBright[7] = {                        // 0x00387658
    0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0x4022000B, 0x4022000C, 0xFFFFFFFF,
};
const DWORD g_vsDeclBloomBlur[6] = {                        // 0x00387674
    0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0x4022000B, 0xFFFFFFFF,
};
const DWORD g_vsDeclComposite[5] = { 0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0xFFFFFFFF }; // 0x0038768C
const DWORD g_vsDeclShapeParticle[3] = { 0x20000000, 0x40320000, 0xFFFFFFFF };                         // 0x003876A0
const DWORD g_vsDeclTrail[6] = {                        // 0x003876AC
    0x20000000, 0x40420000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};

const int g_blurTextureSizes[4] = { 256, 128, 64, 32 };                 // 0x003876C4: side lengths of the square blur textures

const float krGraphicsNearClip = 0.1f;                                  // no reader is known for this one and the next two
const float krGraphicsFarClip  = 200.0f;
const float krGraphicsAspect   = 1.2f;
const float krGammaPower       = 0.95f;                                 // the exponent of the display's gamma ramp

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants77(float r) { return r * krGraphicsScale + r * krGraphicsNearClip + r * krGraphicsFarClip + r * krGraphicsAspect; }

void __stdcall InitViewsAndFonts(CGraphicsManager *gm);   // 0x2EF90 (render/carmeshdraw.h)
void Reset2DRenderState();                               // 0x1BF760 (cg1/twod.h, which clashes with <xtl.h>)

// The packed images of the three linked-in fonts (render/bitmapfonts.h). Construct copies them, back to back, into the block of the
// lock at 0x3FA64C and registers each resource header of the .data copy against the data of the copied one.
extern int            g_rasterExtOffset;                 // 0x00759288 RwRaster plugin offset of the target link
D3DGAMMARAMP g_gammaRamp;                                // 0x0045D1A8
int g_unknown4A1D18[4] = { 0 };                          // 0x004A1D18 nothing touches them

// Vertex shader microcode and pixel shader definitions, and what stands behind them in memory.
#include "shaderdata.inc"
unsigned g_3EAD54 = 0xFF80C0FF;                          // 0x003EAD54 a colour (nothing reads it)
float g_unusedCountdown = -1.0f;                         // 0x003EAD58 counts down in CB3Game::Update, 24 per second; nothing starts it
float g_3EAD5C = 0.3f;                                   // 0x003EAD5C (nothing reads it)
unsigned long g_debugVSProgram[34] = {                    // 0x003EAD60 (created by InitViewsAndFonts, viewsetup.cpp)
    0x00082078, 0x00000000, 0x00EE001B, 0x08361800, 0x20B08800, 0x00000000, 0x00EE201B, 0x08363800, 0x20B04800,
    0x00000000, 0x00EE401B, 0x08365800, 0x20B02800, 0x00000000, 0x00EE601B, 0x08367800, 0x20B01800, 0x00000000,
    0x0047401A, 0xC4355800, 0x20B0E800, 0x00000000, 0x0620121B, 0x980013FF, 0x10A8F848, 0x00000000, 0x0060061B,
    0x3800106C, 0xE0A0F818, 0x00000000, 0x0087601A, 0xC400286A, 0xF0B0E801, 0x00000000,
};

// CMemoryBlock::TryAcquire (0x18BB0) as the game inlines it here (and at 0x13526D in soundmgr).
static __forceinline int TryAcquireInline(CMemoryBlock &block, int id)
{
    if (block.mode >= 0 && block.mode != id)
        return 0;
    if (block.busy != 0)
        return 0;
    block.busy = -1;
    return block.address;
}

// CPackedTable::Fixup (0x1BEEF0) expanded in place: the game does this for the second and third image and calls
// Fixup for the first.
static __forceinline void FixupInline(CPackedTable *t)
{
    t->m_entries = (SPackedEntry *)((char *)t->m_entries + (int)t);
    for (int i = 0; i < t->m_count; i++) {
        const int &k = i;       // ONLY-MATCHING: index through a reference
        t->m_entries[k].m_data += (int)t;
    }
}

// Copies one packed image to `dst`, fixes up both tables and registers the resources (all inlined in 0x3C8A0).
// The game calls Fixup for the first image and expands it for the other two, so there are two helpers. Must stay: the font's fields
// passed by value, the null test inside the helper (only the small font has one), `copy` and `k` as references to const.
static __forceinline void CopyFirstResourceImage(CTexDict *dict, unsigned size, char *&dst)
{
    CPackedTable *src = (CPackedTable *)dict;
    memcpy(dst, src, size);
    CPackedTable *&copy = (CPackedTable *&)dst;
    src->Fixup();
    copy->Fixup();
    for (int i = 0; i < src->m_count; i++) {
        const SPackedEntry &entry = src->m_entries[i];
        D3DResource_Register((D3DResource *)entry.m_data, copy->m_entries[i].m_data);
    }
    dst += size;
}

static __forceinline void CopyResourceImage(CTexDict *dict, unsigned size, char *&dst, bool optional = false)
{
    if (optional && !dict)
        return;
    CPackedTable *src = (CPackedTable *)dict;
    memcpy(dst, src, size);
    CPackedTable *const &copy = (CPackedTable *&)dst;
    FixupInline(src);
    FixupInline(copy);
    for (int i = 0; i < src->m_count; i++) {
        const int &k = i;
        D3DResource_Register((D3DResource *)src->m_entries[k].m_data, copy->m_entries[k].m_data);
    }
    dst += size;
}

#define GM_VS(decl, fn, member) D3DDevice_CreateVertexShader(decl, fn, &member, 0)
#define GM_PS(def, member) D3DDevice_CreatePixelShader(&def, &member)
void __stdcall CreateBlurTargets(CGraphicsManager *gm);

// FUNCTION: 0x0003c8a0
// Brings up the graphics: RenderWare (OpenRenderWare), the blur targets, the textures of the three fonts, every
// vertex/pixel shader the game uses, the cube probe, the 640x480 frame target, and a 0.95 gamma ramp.
void CGraphicsManager::Construct()
{
    m_3b8 = 0;
    BYTE videoFlags = (BYTE)XGetVideoFlags();
    DWORD widescreen = videoFlags & XC_VIDEO_FLAGS_WIDESCREEN;
    m_widescreen = widescreen == XC_VIDEO_FLAGS_WIDESCREEN;
    m_blurSourceWidth = 640;
    m_blurSourceHeight = 480;
    OpenRenderWare(videoFlags, widescreen == XC_VIDEO_FLAGS_WIDESCREEN);
    CreateBlurTargets(this);

    char *block = (char *)TryAcquireInline(g_memoryManager.m_fontTextures, g_memoryManager.mode);
    CopyFirstResourceImage(g_fontGlobal.dict, g_fontGlobal.size, block);
    CopyResourceImage(g_fontHead.dict, g_fontHead.size, block);
    CopyResourceImage(g_fontSmall.dict, g_fontSmall.size, block, true);

    InitViewsAndFonts(this);
    GM_VS(g_vsDeclCar, g_vsCarCode, m_carVS);
    GM_VS(g_vsDeclCarSkinned, g_vsCarSkinnedCode, m_carSkinnedVS);
    GM_PS(g_psCarGlassDef, m_carGlassPS);
    GM_PS(g_psCarGlassReflectionDef, m_carGlassReflectionPS);
    GM_PS(g_psCarOpaqueDef, m_carOpaquePS);
    GM_PS(g_psCarPassMask02Def, m_carPassMask02PS);
    GM_PS(g_psCarPassMaskFCDef, m_carPassMaskFCPS);
    GM_PS(g_psCarBlendedDef, m_carBlendedPS);
    GM_VS(g_vsDeclTrack, g_vsTrackCode, m_trackVS);
    GM_VS(g_vsDeclTrackTint, g_vsTrackTintCode, m_trackTintVS);
    GM_VS(g_vsDeclTrackTint, g_vsTrackTintFlag40Code, m_trackTintFlag40VS);
    GM_VS(g_vsDeclTrackTint, g_vsTrackCameraTintCode, m_trackCameraTintVS);
    GM_PS(g_psTrackDef, m_trackPS);
    GM_PS(g_psTrackKind6Def, m_trackKind6PS);
    GM_PS(g_psTrackKind1Def, m_trackKind1PS);
    GM_PS(g_psTrackKind7Def, m_trackKind7PS);
    GM_PS(g_psTrackKind10Def, m_trackKind10PS);
    GM_PS(g_psTrackCameraTintDef, m_trackCameraTintPS);
    GM_VS(g_vsDeclTrackKind9, g_vsTrackKind9Code, m_trackKind9VS);
    GM_VS(g_vsDeclTrackKind8, g_vsTrackKind8Code, m_trackKind8VS);
    GM_PS(g_psTrackKind8Def, m_trackKind8PS);
    GM_PS(g_psTrackKind8Flag18Def, m_trackKind8Flag18PS);
    GM_PS(g_psTrackKind8Flag80Def, m_trackKind8Flag80PS);
    GM_VS(g_vsDeclUnused, g_vsUnusedCode, m_unusedVS);
    GM_VS(g_vsDeclBlobShadow, g_vsBlobShadowCode, m_blobShadowVS);
    GM_PS(g_psBlobShadowDef, m_blobShadowPS);
    GM_PS(g_psUnusedDef, m_unusedPS);
    GM_VS(g_vsDeclTrack, g_vsMirroredSkyCode, m_mirroredSkyVS);
    GM_PS(g_psMirroredSkyDef, m_mirroredSkyPS);
    GM_VS(g_vsDeclTrack, g_vsWaterCode, m_waterVS);
    GM_PS(g_psWaterDef, m_waterPS);
    GM_VS(g_vsDeclTrackLine, g_vsTrackLineCode, m_trackLineVS);
    GM_PS(g_psTrackLineDef, m_trackLinePS);
    GM_VS(g_vsDeclSkyDome, g_vsSkyDomeCode, m_skyDomeVS);
    GM_VS(g_vsDeclSkyDome, g_vsSkyDomeMode4Code, m_skyDomeMode4VS);
    GM_PS(g_psSkyDomeDef, m_skyDomePS);
    GM_VS(g_vsDeclFlareA, g_vsFlareACode, m_sunTestVS);
    GM_PS(g_psFlareADef, m_sunTestPS);
    GM_VS(g_vsDeclFlareB, g_vsFlareBCode, m_sunVS);
    GM_PS(g_psFlareBDef, m_sunPS);
    GM_PS(g_psCompositeDef, m_compositePS);
    GM_VS(g_vsDeclBloomBright, g_vsBloomBrightCode, m_bloomVS_A);
    GM_VS(g_vsDeclBloomBlur, g_vsBloomBlurCode, m_bloomVS_B);
    GM_VS(g_vsDeclComposite, g_vsCompositeCode, m_compositeVS);
    GM_PS(g_psBloomBrightDef, m_bloomBrightPS);
    GM_PS(g_psBloomBlurVDef, m_bloomBlurVPS);
    GM_PS(g_psBloomBlurHDef, m_bloomBlurHPS);
    GM_VS(g_vsDeclShapeParticle, g_vsShapeParticleCode, m_shapeParticleVS);
    GM_PS(g_psScreenBlurDef, m_screenBlurPS);
    GM_PS(g_psScreenBlur2Def, m_screenBlurPS2);
    GM_PS(g_psTrailDef, m_trailPS);
    GM_VS(g_vsDeclTrail, g_vsTrailCode, m_trailVS);
    GM_PS(g_psTrackScreenSpaceDef, m_trackScreenSpacePS);
    GM_VS(g_vsDeclTrack, g_vsTrackScreenSpaceCode, m_trackScreenSpaceVS);

    m_cullMode = D3DCULL_CW;
    m_netClock = 0;
    InitCubeProbe(&m_cubeProbe);
    m_waterFrame = 0;
    m_waterTick = 0;
    RwRaster *raster = RwRasterCreate(640, 480, 32, 0x85);
    RwRaster *zRaster = RwRasterCreate(640, 480, 32, 1);
    *(void **)((char *)raster + g_rasterExtOffset) = m_blurSurfaces[0];
    CRenderTarget *target = (CRenderTarget *)m_sceneTarget;
    target->CreateFromRasters(raster, zRaster);
    target->m_lodScale = 1.0f;

    for (int i = 0; i < 256; i++) {
        // must stay powf: the game's exponent is (double)0.95f (0x3B20F8 = 0.949999988), not 0.95
        BYTE v = (BYTE)(int)(powf(i * (1.0f / 255.0f), krGammaPower) * 255.0f);
        g_gammaRamp.red[i] = v;
        g_gammaRamp.green[i] = v;
        g_gammaRamp.blue[i] = v;
    }
    D3DDevice_SetGammaRamp(D3DSGR_NO_CALIBRATION, &g_gammaRamp);
    Reset2DRenderState();
}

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

// FUNCTION: 0x0003d620
// A linear surface in its own contiguous write-combined memory (the reduced-size blur targets).
void CreateSurface(D3DSurface *surface, UINT width, UINT height, D3DFORMAT format)
{
    UINT pitch = GetFormatBitsPerPixel(format) * width >> 3;
    DWORD data = (DWORD)XPhysicalAlloc(pitch * height, MAXULONG_PTR, D3DTILE_ALIGNMENT,
                                       PAGE_READWRITE | PAGE_WRITECOMBINE) & 0x7FFFFFFF;
    XGSetSurfaceHeader(width, height, format, surface, data, pitch);
}

// RenderWare's start and end (rw/rwcore.h does not declare them; plain cdecl).
extern "C" {
int  RwEngineInit(void *memFuncs, unsigned flags, unsigned resArenaSize);   // 0x1DB200
void RwFrameSetStaticPluginsSize(int arg);                                          // 0x1DD310
void RpWorldPluginAttach();                                                 // 0x1ED200
void _rwXbGetDefaultVideoMode(void *mode);                                  // 0x1DD490
int  RwEngineOpen(void *initParams);                                        // 0x1DB150
int  RwEngineStart();                                                       // 0x1DACF0
void RwEngineClose();                                                 // 0x1DADC0
void RwEngineTerm();                                                 // 0x1DAE20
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

// What RenderWare wants to know when it is started: here only the picture's size and rate.
struct RwXbStartParams
{
    RwXbVideoMode *mode;
};

// FUNCTION: 0x0003d690 ?OpenRenderWare@CGraphicsManager@@QAEXHH@Z
// Brings RenderWare up in the video mode the console is set to (PAL50/PAL60/NTSC, 480p HDTV,
// widescreen), then clears and swaps the first two frames to blank the screen.
// Neither parameter is read (the flags are read again below); 0x3C8A0's code shows that something uses them.
void CGraphicsManager::OpenRenderWare(int videoFlags, int widescreen)
{
    m_bitsPerPixel = 32;
    m_width = 640;
    m_height = 480;
    m_displayWidth = 640;
    m_displayHeight = 480;
    g_pal50Hz = m_pal50 = false;
    g_progressiveScan = 0;
    m_safeAreaLeft = 0;
    m_safeAreaRight = 0;
    m_safeAreaTop = 16;
    m_safeAreaWidth = 640;
    m_safeAreaHeight = 448;
    RwEngineInit(NULL, 1, 0x4000);
    RwFrameSetStaticPluginsSize(0);
    RpWorldPluginAttach();
    RwXbVideoMode videoMode;
    RwXbStartParams startParams;
    _rwXbGetDefaultVideoMode(&videoMode);
    startParams.mode = &videoMode;
    videoMode.flags = D3DPRESENTFLAG_10X11PIXELASPECTRATIO;
    if (m_widescreen) {
        videoMode.flags = D3DPRESENTFLAG_10X11PIXELASPECTRATIO | D3DPRESENTFLAG_WIDESCREEN;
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
        videoMode.flags |= D3DPRESENTFLAG_INTERLACED;
    } else {
        if (!((XGetAVPack() == XC_AV_PACK_HDTV) && (XGetVideoFlags() & XC_VIDEO_FLAGS_HDTV_480p))) {
            videoMode.flags |= D3DPRESENTFLAG_INTERLACED;
        } else {
            videoMode.flags |= D3DPRESENTFLAG_PROGRESSIVE;
            g_progressiveScan = 1;
        }
        videoMode.refreshRate = 60;
    }
    videoMode.backBufferCount = 1;
    videoMode.width = m_displayWidth;
    videoMode.height = m_displayHeight;
    videoMode.format = D3DFMT_LIN_A8R8G8B8;
    videoMode.depthFormat = D3DFMT_LIN_D24S8;
    videoMode.multiSample = D3DMULTISAMPLE_NONE;
    videoMode.interval = 1;
    RwEngineOpen(&startParams);
    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return;
    }
    m_bootDepthStencil = D3DDevice_GetDepthStencilSurface2();
    D3DDevice_Clear(0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);
    D3DDevice_Swap(0);
    D3DDevice_Clear(0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);
    D3DDevice_Swap(0);
}

// FUNCTION: 0x0003d890
// Creates the manager's off-screen targets: the tiled 640x480 target and three reduced linear
// ones, then four R5G6B5 textures (256, 128, 64, 32) with their level-0 surfaces as render
// targets.
void __stdcall CreateBlurTargets(CGraphicsManager *gm)
{
    CreateTiledSurface(2, (D3DSurface *)gm->m_blurSurfaces[0], 640, 480, D3DFMT_LIN_A8R8G8B8);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[1], 320, 240, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[2], 160, 120, D3DFMT_LIN_R5G6B5);
    CreateSurface((D3DSurface *)gm->m_blurSurfaces[3], 160, 120, D3DFMT_LIN_R5G6B5);

    for (int level = 0; level < 4; level++) {
        D3DDevice_CreateTexture(g_blurTextureSizes[level], g_blurTextureSizes[level], 1, 0, D3DFMT_R5G6B5, 0,
                                &gm->m_targetTextures[level]);
        D3DTexture_GetSurfaceLevel(gm->m_targetTextures[level], 0, &gm->m_renderTargets[level]);
    }
    gm->m_renderTargetCount = 4;
}

