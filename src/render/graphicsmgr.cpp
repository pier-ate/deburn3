// graphicsmgr (config/tu_split.csv tu 75, 0x3C8A0-0x3D9E0, .CRT$XCU segment 69).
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
#include "input/options.h"
#include "gamemodes/statustable_aae48.h"

// ---- CGraphicsManager::Construct (0x3C8A0) -------------------------------------------------------------------
#include "cg1/spheretree.h"             // CPackedTable
#include "game/locks.h"                 // CLock
#include "cg1/rendertarget.h"           // CRenderTarget
#include <math.h>

// The file's own constants, in the game's order (row 77 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).

// The vertex shader declarations Construct passes to D3D: an array ends with 0xFFFFFFFF. (q14x: from shaderdata.cpp; the game has them here,
// between two of the file's own numbers.)
const DWORD g_vsDecl387558[5] = { 0x20000000, 0x40320000, 0x40160002, 0x40220009, 0xFFFFFFFF }; // 0x00387558
const DWORD g_vsDecl38756C[8] = {                        // 0x0038756C
    0x20000000, 0x40320000, 0x40160002, 0x40220009, 0x20000001, 0x40250004, 0x40440005, 0xFFFFFFFF,
};
const DWORD g_vsDecl38758C[6] = {                        // 0x0038758C
    0x20000000, 0x40320000, 0x40160002, 0x40400003, 0x40220009, 0xFFFFFFFF,
};
const DWORD g_vsDecl3875A4[6] = {                        // 0x003875A4
    0x20000000, 0x40320000, 0x50010000, 0x40400003, 0x40220009, 0xFFFFFFFF,
};
const DWORD g_vsDecl3875BC[6] = {                        // 0x003875BC
    0x20000000, 0x40320000, 0x50010000, 0x40400003, 0x50020000, 0xFFFFFFFF,
};
const DWORD g_vsDecl3875D4[5] = { 0x20000000, 0x40320000, 0x40160002, 0x40220009, 0xFFFFFFFF }; // 0x003875D4
const DWORD g_vsDecl3875E8[4] = { 0x20000000, 0x40320000, 0x40220009, 0xFFFFFFFF };             // 0x003875E8
const DWORD g_vsDecl3875F8[3] = { 0x20000000, 0x40320000, 0xFFFFFFFF };                         // 0x003875F8
const DWORD g_vsDecl387604[4] = { 0x20000000, 0x40320000, 0x40220009, 0xFFFFFFFF };             // 0x00387604
const DWORD g_vsDecl387614[6] = {                        // 0x00387614
    0x20000000, 0x40320000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};
const DWORD g_vsDecl38762C[5] = { 0x20000000, 0x40320000, 0x40400003, 0x40220009, 0xFFFFFFFF }; // 0x0038762C
const DWORD g_vsDecl387640[6] = {                        // 0x00387640
    0x20000000, 0x40420000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};
const DWORD g_vsDecl387658[7] = {                        // 0x00387658
    0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0x4022000B, 0x4022000C, 0xFFFFFFFF,
};
const DWORD g_vsDecl387674[6] = {                        // 0x00387674
    0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0x4022000B, 0xFFFFFFFF,
};
const DWORD g_vsDecl38768C[5] = { 0x20000000, 0x40220000, 0x40220009, 0x4022000A, 0xFFFFFFFF }; // 0x0038768C
const DWORD g_vsDecl3876A0[3] = { 0x20000000, 0x40320000, 0xFFFFFFFF };                         // 0x003876A0
const DWORD g_vsDecl3876AC[6] = {                        // 0x003876AC
    0x20000000, 0x40420000, 0x40400003, 0x40220009, 0x4022000A, 0xFFFFFFFF,
};

const int g_blurTextureSizes[4] = { 256, 128, 64, 32 };                 // 0x003876C4: side lengths of the square blur textures

const float krGraphicsNearClip = 0.1f;                                  // no reader is known for this one and the next two
const float krGraphicsFarClip  = 200.0f;
const float krGraphicsAspect   = 1.2f;
const float krGammaPower       = 0.95f;                                 // the exponent of the display's gamma ramp

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants77(float r) { return r * krGraphicsScale + r * krGraphicsNearClip + r * krGraphicsFarClip + r * krGraphicsAspect; }

struct SCubeProbe;
void __stdcall InitBlurEffects(CGraphicsManager *gm);   // 0x2EF90 (render/radialblur.h)
void __stdcall InitCubeProbe(SCubeProbe *probe);         // 0x40B90 (render/water.h)
void Reset2DRenderState();                               // 0x1BF760 (cg1/twod.h, which clashes with <xtl.h>)

// The packed images of the three linked-in fonts (radialblur.cpp). Construct copies them, back to back, into the block of the lock at
// 0x3FA64C and registers each resource header of the .data copy against the data of the copied one.
// (q31x) They are the words g_globalFontDict, g_globalFontDictSize, g_smallFont .. g_headFontDictSize one behind the other (global, small,
// head font). Construct matches only when it reads them as an array (as six names: one row left in 280 forms), so the array is a second
// name for the first of them.
struct SResourceImage
{
    CPackedTable *table;
    unsigned      size;
    void         *nextFont;
};
extern SResourceImage g_resourceImages[3];               // 0x003E7B9C
#pragma comment(linker, "/alternatename:?g_resourceImages@@3PAUSResourceImage@@A=?g_globalFontDict@@3PAUCTexDict@@A")
extern int            g_rasterExtOffset;                 // 0x00759288 RwRaster plugin offset of the target link
D3DGAMMARAMP g_gammaRamp;                                // 0x0045D1A8

// Vertex shader microcode and pixel shader definitions, and what stands behind them in .data (q31x: not const, and in this file: they lie
// between the data of skids.cpp and hud_008.cpp).
#include "shaderdata.inc"
unsigned g_3EAD54 = 0xFF80C0FF;                          // 0x003EAD54 a colour (q27x: nothing reads it)
float g_3EAD58 = -1.0f;                                  // 0x003EAD58
float g_3EAD5C = 0.3f;                                   // 0x003EAD5C (q27x: nothing reads it)
unsigned long g_blurVSProgram[34] = {                    // 0x003EAD60 (created by InitBlurEffects, render_r059.cpp)
    0x00082078, 0x00000000, 0x00EE001B, 0x08361800, 0x20B08800, 0x00000000, 0x00EE201B, 0x08363800, 0x20B04800,
    0x00000000, 0x00EE401B, 0x08365800, 0x20B02800, 0x00000000, 0x00EE601B, 0x08367800, 0x20B01800, 0x00000000,
    0x0047401A, 0xC4355800, 0x20B0E800, 0x00000000, 0x0620121B, 0x980013FF, 0x10A8F848, 0x00000000, 0x0060061B,
    0x3800106C, 0xE0A0F818, 0x00000000, 0x0087601A, 0xC400286A, 0xF0B0E801, 0x00000000,
};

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
    for (int i = 0; i < t->m_count; i++) {
        const int &k = i;       // gives the third image's register loop its [entries + offset] order (0x3CB23)
        t->m_entries[k].m_data += (int)t;
    }
}

// Copies one packed image to `dst`, fixes up both tables and registers the resources (all inlined in 0x3C8A0).
// The game calls Fixup out of line for the first image and expands it for the other two, so there are two helpers.
static __forceinline void CopyFirstResourceImage(const SResourceImage &img, char *&dst)
{
    CPackedTable *src = img.table;
    memcpy(dst, src, img.size);
    CPackedTable *&copy = (CPackedTable *&)dst;
    src->Fixup();
    copy->Fixup();
    for (int i = 0; i < src->m_count; i++) {
        const SPackedEntry &entry = src->m_entries[i];
        D3DResource_Register((D3DResource *)entry.m_data, copy->m_entries[i].m_data);
    }
    dst += img.size;
}

static __forceinline void CopyResourceImage(const SResourceImage &img, char *&dst)
{
    CPackedTable *src = img.table;
    memcpy(dst, src, img.size);
    CPackedTable *&copy = (CPackedTable *&)dst;
    FixupInline(src);
    FixupInline(copy);
    for (int i = 0; i < src->m_count; i++)
        D3DResource_Register((D3DResource *)src->m_entries[i].m_data, copy->m_entries[i].m_data);
    dst += img.size;
}

#define GM_FIELD(off) (reinterpret_cast<DWORD *>(reinterpret_cast<char *>(this) + (off)))
#define GM_VS(decl, fn, off) D3DDevice_CreateVertexShader(decl, fn, GM_FIELD(off), 0)
#define GM_PS(def, off) D3DDevice_CreatePixelShader(&def, GM_FIELD(off))
void __stdcall CreateBlurTargets(CGraphicsManager *gm);

// FUNCTION: 0x0003c8a0 (MATCH, m3b 1 -> 0: FixupInline indexes through a `const int &`; the last row was in the loop AFTER it. i4b 696 -> 1: the masked video flags are used once more after the widescreen test, by something that
//   leaves no code: OpenRenderWare takes them as parameters it never reads. That gives the game's `movzx eax,al; and eax,1;
//   cmp eax,1; sete al`, keeps the 1 as a register constant from the top of the function, and with that `this` wins EBX and
//   arrives in EAX (ours had it on the stack). The first image has its own helper that calls Fixup, the raster store comes
//   before `target`, CreateFromRasters is the real body in the harness. Older attempts:
//   docs/research/batches/w35.md, h11b.md.)
// Brings up the graphics: RenderWare (OpenRenderWare), the blur targets, the packed shader images, every
// vertex/pixel shader the game uses, the cube probe, the 640x480 frame target, and a 0.95 gamma ramp.
void CGraphicsManager::Construct()
{
    *GM_FIELD(0x3B8) = 0;
    BYTE videoFlags = (BYTE)XGetVideoFlags();
    DWORD widescreen = videoFlags & XC_VIDEO_FLAGS_WIDESCREEN;
    m_widescreen = widescreen == XC_VIDEO_FLAGS_WIDESCREEN;
    *GM_FIELD(0x4F8) = 640;
    *GM_FIELD(0x4FC) = 480;
    OpenRenderWare(videoFlags, widescreen == XC_VIDEO_FLAGS_WIDESCREEN);
    CreateBlurTargets(this);

    char *block = (char *)TryAcquireInline(g_statusTable.m_lock1D, g_statusTable.mode);
    CopyFirstResourceImage(g_resourceImages[0], block);     // the global font's textures
    CopyResourceImage(g_resourceImages[2], block);          // the headline font's
    if (g_resourceImages[1].table)
        CopyResourceImage(g_resourceImages[1], block);      // the small font's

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
    target->m_90 = 1.0f;

    for (int i = 0; i < 256; i++) {
        // math.h's inline powf: the exponent is (double)0.95f (.rdata 0x3B20F8 = 0.949999988), not 0.95 (f25a)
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

// FUNCTION: 0x0003d690 ?OpenRenderWare@CGraphicsManager@@QAEXHH@Z (MATCH: PAL_60Hz set keeps 60 Hz, and the PAL arms share one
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
    g_45B9B8 = 0;
    m_safeAreaLeft = 0;
    m_safeAreaRight = 0;
    m_safeAreaTop = 16;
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

