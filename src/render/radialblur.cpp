// radialblur (config/tu_split.csv tu 58, 0x2EBE0-0x32020, .CRT$XCU segment 52): render-part sets
// and view set-up of the speed/crash blur passes. Only the small helpers are decompiled so far.
// Not decompiled: 0x318E0 is not a function start (the config/ctxpack extent is a false start: the
// bytes are the tail of the code before 0x31914 that begins mid-instruction at 0x318DF).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <xtl.h>
#include "core/conv.h"
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/radialblur.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "track/texdict.h"
#include "rw/rwcore.h"
#include "cg1/packedtexture.h"
#include "audio/enginesoundcfg.h"
#include "cg1/rendertarget.h"
#include "audio/soundmgr.h"          // g_audioTime
#include <xgmath.h>
#include <xmmintrin.h>

void __stdcall DrawPart(CGraphicsManager *gm, SBlurPart *part, void *arg);        // 0x31AB0
float g_blurConst;                                                              // 0x004A1CF4
extern CTexDict *g_hudTextures;                                                 // 0x004D1FE0
extern char g_blurSlotTable[];                                                  // 0x004D6C90 (ResetBlurSlotTable's EAX at 0x2F2CF)
void HudBeginBatch();                                                           // 0x1C72F0
void HudEndBatch();                                                             // 0x1C6F30
void Set2DMode(int mode);                                                       // 0x1C82E0 (mode in ESI)
void Flush2D();                                                                 // 0x1C69C0
extern unsigned int g_2dBatchCount;                                             // 0x004A1B9C
void Draw2DFlatRects(const CVec2 *rects, const CVec4 *colour, const CVec2 *origin, int count);   // 0x1C75C0
static const int kScreenQuadModes[] = { 0, 1, 5, 2 };                           // 0x386738 (more entries follow)                                                  // 0x004D6C90

// FUNCTION: 0x0002ebe0 (NONMATCHING only scheduling: the original stores f1c before `push esi`, stores the mask right after Find and f84 before f90/f94; mine moves `push esi` earlier and delays the mask and f84 stores; tried: CVec4 ctor/setzero/local zero, direct zero60.v = setzero 18, g_audioTime escaped, _stricmp stand-in clobbering XMM, f84 store moved last 19 / before f80 20; suspect: scheduler tie, maybe a field type or inline-helper split in the original; best score 16)
// Resets a blur view to its defaults and looks up its mask texture.
bool InitBlurView(SBlurView *view)
{
    view->f00 = 0.5f;
    view->f04 = 0.5f;
    view->f08 = 0.5f;
    view->f0c = 0.5f;
    view->f10 = 0.99f;
    view->f14 = 0.99f;
    view->f18 = 1.0f;
    view->f1c = 0.0f;
    view->f20 = 0.0f;
    view->f24 = 0.0f;
    view->f28 = 0.0f;
    view->b30 = 0;
    view->mask = g_hudTextures->Find("radialblurmask");
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    view->zero60 = zero;
    view->f70 = 0.5f;
    view->f74 = 0.5f;
    view->f78 = 0.9999f;
    view->f7c = 0.9999f;
    view->f80 = 0.0f;
    view->f84 = g_audioTime;
    view->f90 = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
    return true;
}

static __forceinline void FreeViewSlot(char *v)
{
    RwRasterDestroy(*(RwRaster **)(v + 0x08));
    RwRasterDestroy(*(RwRaster **)(v + 0x0C));
    RwFrameDestroy(*(RwFrame **)(v + 0x04));
    _rwObjectHasFrameSetFrame(*(void **)(v + 0x00), NULL);
    RwCameraDestroy(*(RwCamera **)(v + 0x00));
    *(int *)(v + 0x08) = 0;
    *(int *)(v + 0x0C) = 0;
    *(int *)(v + 0x00) = 0;
    *(int *)(v + 0x04) = 0;
    *(int *)(v + 0x10) = 0;
}

// FUNCTION: 0x0002ecc0
// Creates the manager's render targets (the full-size one at +0x310; the views at +0x90 and +0x130 are created
// empty) and gives them a 15 degree view window with near 0.5 / far 10000. gm is the manager (+0x00 width, +0x04
// height, +0x08 depth).
void __stdcall CreateEffectTargets(CGraphicsManager *gm)
{
    float tmp2;
    float tmp3;
    CGraphicsManager *gm_2 = gm;
    CGraphicsManager *tmp5 = gm_2;
    tmp5 = gm_2 = tmp5;
    CRenderTarget *main = (CRenderTarget *)(0x310 + ((char *)tmp5));
    main->Create(*(int *)(((char *)tmp5) + 0x00), *(int *)(((char *)tmp5) + 0x04), *(int *)(0x08 + ((char *)tmp5)));
    main->m_90 = 1.0f;
    CRenderTarget *a = (CRenderTarget *)(0x90 + ((char *)tmp5));
    RwV2d *recip = (RwV2d *)((char *)main + 0x50);
    {
        a->Create(0, 0, 0);
    }
    a->m_90 = 1.0f;
    CRenderTarget *b = (CRenderTarget *)(0x130 + ((char *)tmp5));
    b->Create(0, 0, 0);
    b->m_90 = 1.0f;
    float x = Tan(0.261799395f) * main->m_viewScale;
    {
        ((RwV2d *)((char *)main + 0x48))->x = x;
        {
            tmp2 = x;
            float y = tmp2 / main->m_aspect;
            {
                *(float *)(0x4C + ((char *)main)) = y;
            }
            tmp3 = x;
            recip->x = 1.0f / tmp3;
            recip->y = 1.0f / y;
        }
        RwCameraSetViewWindow(main->m_camera, (RwV2d *)(0x48 + (char *)main));
    }
    {
        *(float *)& main->m_6C = g_k3A7964;
        CRenderTarget *tmp0 = main;
        CRenderTarget *tmp9 = tmp0;
        tmp9->SetNearClip(0.5f);
    }
    main->SetFarClip(g_k3A340C);
    a->SetNearClip(0.5f);
    a->SetFarClip(g_k3A340C);
    b->SetNearClip(0.5f);
    b->SetFarClip(g_k3A340C);
}

// FUNCTION: 0x0002ee70
// Frees the render targets, frames and cameras of the manager's three views (slots at +0xE8,
// +0x188 and +0x368; each holds camera, frame and two rasters) and clears the pointers.
void CGraphicsManager::Func_2EE70()
{
    char *self = (char *)this;
    FreeViewSlot(self + 0xE8);
    FreeViewSlot(self + 0x188);
    FreeViewSlot(self + 0x368);
}

// FUNCTION: 0x0002ffe0
// Fills the current camera's whole screen with `colour`, halved in RGB (scale 0.5, 0.5, 0.5, 1) in
// the 2D blend mode kScreenQuadModes[mode], then restores mode 0.
void CGraphicsManager::DrawScreenQuad(const CVec4 *colour, int mode)
{
    CVec4 scale;
    scale.x = 0.5f;
    scale.y = 0.5f;
    scale.z = 0.5f;
    scale.w = 1.0f;
    const int *cam = *(const int **)((char *)this + 0x3B0);
    CVec2 rect[2];
    rect[0].x = 0.0f;
    rect[0].y = 0.0f;
    rect[1].x = (float)cam[0x78 / 4];
    rect[1].y = (float)cam[0x7C / 4];
    HudBeginBatch();
    Set2DMode(kScreenQuadModes[mode]);
    CVec4 tint = *colour * scale;
    Draw2DFlatRects(rect, &tint, rect, 1);
    Set2DMode(0);
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
}

struct CFont;
// The bitmap fonts' slots (0x003E7B98, stride 0xC): font, its texture dictionary and a flag word.
struct SFontSlot
{
    CFont    *font;
    CTexDict *dict;
    int       flags;
};
extern SFontSlot g_fontSlots[3];                                                // 0x003E7B98
extern const char *g_globalFontName;                                            // 0x003C84C8 "GlobalFont"
extern const char *g_headFontName;                                              // 0x003C84CC "HeadFont"
extern DWORD g_debugVertexShader;                                               // 0x00460764
extern const DWORD g_blurVSDecl[];                                              // 0x00387CD4
extern DWORD g_blurVSProgram[];                                                 // 0x003EAD60
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
struct SBlurTune                                                                // 0x004D6FE0
{
    float f00, f04, f08, f0c, f10, f14, f18, f1c;
    char pad20[5];
    unsigned char b25;
};
extern SBlurTune g_blurTune;
extern int g_modelBlurResetState[6];                                            // 0x004D6C90
void Init2DState();                                                             // 0x1C7150
void FontEqualiseDigits(CFont *font);                                           // 0x1C1480 (font in EDI)

struct SVec2f { float x, y; };
// The manager's blur-effect fields as 0x2EF90 sees them (placeholder names).
struct SBlurEffectsView
{
    char     pad00[0x0C];
    unsigned char b0c;                      // +0x0C
    char     pad0d[2];
    unsigned char b0f;                      // +0x0F
    CFont   *fonts[3];                      // +0x10 the three bitmap fonts
    SVec2f   v1c;                           // +0x1C
    char     pad24[4];
    SVec2f   v28;                           // +0x28
    SVec2f   v30;                           // +0x30
    int      i38[4];                        // +0x38
    char     pad48[0x68 - 0x48];
    float    t68[5];                        // +0x68 15 30 60 20 80
};

static __forceinline void SetBlurTimes(SBlurEffectsView *v)
{
    v->t68[0] = 15.0f;
    v->t68[1] = g_k3A7964;
    v->t68[2] = 60.0f;
    v->t68[3] = 20.0f;
    v->t68[4] = 80.0f;
}

// Loads one font of the font table: its texture comes from the slot's dictionary; a font file
// that is still a file image gets its glyph table relocated (inlined) before the digits are equalised.
static __forceinline void LoadBlurFont(CFont **slot, CTexDict *dict, const char *name)
{
    CTexture *tex = dict->Find(name);
    char *f = (char *)*slot;
    *(CTexture **)(f + 4) = tex;
    if (*(int *)(f + 0x18) == 0) {
        *(int *)(f + 0x1C) += (int)f;
        int *glyphs = (int *)(f + 0x20);
        for (int i = 0x80; i != 0; i--, glyphs++)
            *glyphs += (int)f;
        *(int *)(f + 0x18) = 1;
    }
    FontEqualiseDigits(*slot);
}

// FUNCTION: 0x0002ef90 (NONMATCHING structure, frame, registers and the font blocks match; only scheduling differs: the game loads the font-table dict/font pointers (esi/edx/ecx) early between the first stores, ecx from [3E7B98] after the tune stores and eax=[3E7BA4] after the -1 stores, ours loads them right before the font stores; tried: CONV_STACK(gm), pad24, slot pointer reload per font, unescaped font table with dynamic init, hoisted locals for dict0/font0..2)
// Sets up the manager's blur effects: the debug vertex shader, the effect render targets, the view
// defaults, the global blur tuning values and the three bitmap fonts, then selects view 0.
void __stdcall InitBlurEffects(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    SBlurEffectsView *v = (SBlurEffectsView *)gm;
    char *self = (char *)gm;
    Init2DState();
    D3DDevice_CreateVertexShader(g_blurVSDecl, g_blurVSProgram, &g_debugVertexShader, 0);
    g_blurEffectsOn = true;
    CreateEffectTargets(gm);
    v->i38[0] = 0;
    v->i38[1] = 0;
    v->i38[2] = 0;
    v->i38[3] = 0;
    v->v1c.x = 0.0f;
    v->v1c.y = 0.0f;
    v->v28 = v->v1c;
    *(int *)(self + 0x3B0) = 0;
    *(int *)(self + 0x3B4) = 0;
    v->b0c = 0;
    v->b0f = 0;
    v->v30 = v->v28;
    CTexDict *dict0 = g_fontSlots[0].dict;
    CFont *font2 = g_fontSlots[2].font;
    CFont *font0 = g_fontSlots[0].font;
    CFont *font1 = g_fontSlots[1].font;
    // Exact .rdata values (0x3B18C8..D4; esc41: 0.0399438f/0.960056f/0.183571f were one ulp or more
    // off, which the harness can't see because it masks constants). f10 + f14 == 1 exactly.
    g_blurTune.f00 = 0.039943766f;      // 0x3D239C13
    g_blurTune.f10 = 0.18357098f;       // 0x3E3BFA08
    g_blurTune.f04 = 0.96005625f;       // 0x3F75C63F
    g_blurTune.f14 = 0.816429f;         // 0x3F51017E
    g_blurTune.f18 = 1.0f;
    g_blurTune.f1c = 1.0f;
    g_blurTune.f08 = 1.0f;
    g_blurTune.f0c = 1.0f;
    g_blurTune.b25 = 0;
    for (int i = 0; i < 6; i++)
        g_modelBlurResetState[i] = -1;
    SetBlurTimes(v);
    *(float *)(self + 0x260) = 0.0f;
    *(float *)(self + 0x264) = 0.0f;
    *(float *)(self + 0x268) = 1.0f;
    *(float *)(self + 0x300) = 0.0f;
    *(float *)(self + 0x304) = 0.0f;
    *(float *)(self + 0x308) = 1.0f;
    v->fonts[0] = font0;
    v->fonts[1] = font2;
    v->fonts[2] = font1;
    *(unsigned char *)(self + 0x49) = 0;
    LoadBlurFont(&v->fonts[0], dict0, g_globalFontName);
    LoadBlurFont(&v->fonts[1], g_fontSlots[2].dict, g_headFontName);
    LoadBlurFont(&v->fonts[2], g_fontSlots[1].dict, "SmallFont");
    SetBlurTimes(v);
    gm->SetView(0);
    *(float *)(self + 0x37C) = -1.0f;
    *(float *)(self + 0xFC) = -1.0f;
    *(float *)(self + 0x19C) = -1.0f;
    *(int *)(self + 0x80) = 1;
}

// FUNCTION: 0x0002f260
// One-time set-up of the manager's glass overlay (windscreen damage) state: looks up its four
// textures, resets the two blur views and the slot table and turns every layer on. Called by
// the race start-up through g_graphicsManager.
bool __stdcall InitGlassOverlay(CGraphicsManager *gm)
{
    char *self = (char *)gm;
    *(int *)(self + 0x7C) = 0;
    *(CTexture **)(self + 0x38) = g_hudTextures->Find("UnbrokenGlass");
    *(CTexture **)(self + 0x3C) = g_hudTextures->Find("CrackedGlass");
    *(CTexture **)(self + 0x40) = g_hudTextures->Find("SmashedGlass");
    *(CTexture **)(self + 0x44) = g_hudTextures->Find("VehicleUnderside");
    InitBlurView((SBlurView *)(self + 0x1D0));
    InitBlurView((SBlurView *)(self + 0x270));
    ResetBlurSlotTable(g_blurSlotTable);
    self[0x48] = 0;
    *(int *)(self + 0x4C) = 0;
    self[0x5C] = 0;
    self[0x55] = 1;
    self[0x56] = 1;
    self[0x57] = 1;
    self[0x58] = 1;
    self[0x59] = 1;
    self[0x5A] = 1;
    self[0x5B] = 1;
    self[0x5D] = 1;
    self[0x5E] = 1;
    self[0x5F] = 1;
    self[0x60] = 1;
    self[0x61] = 1;
    self[0x62] = 1;
    self[0x63] = 1;
    self[0x64] = 1;
    self[0x54] = 1;
    *(int *)(self + 0x80) = 0x17;
    return true;
}

// FUNCTION: 0x0002f330
// Picks the view's camera/state pair for `view` (0 = full screen, 1 = top half, 2 = bottom half;
// any other value keeps the current pair), then starts updating its RenderWare camera.
void CGraphicsManager::BeginView(int view)
{
    char *self = (char *)this;
    char *camState, *aux;
    switch (view) {
    case 0:
        camState = self + 0x310;
        aux = self + 0x1D0;
        break;
    case 1:
        camState = self + 0x90;
        aux = self + 0x1D0;
        break;
    case 2:
        camState = self + 0x130;
        aux = self + 0x270;
        break;
    default:
        goto begin;
    }
    *(char **)(self + 0x3B0) = camState;
    *(char **)(self + 0x3B4) = aux;
begin:
    RwCameraBeginUpdate(*(RwCamera **)(*(char **)(self + 0x3B0) + 0x58));
}

// Fields of one of the manager's three view slots (0xA0 bytes each, starting at +0x90). Names are placeholders.
struct SGmView
{
    char       pad00[0xF0];
    RwRaster  *raster0;                 // +0xF0 (view slot 0 relative to the manager)
    RwRaster  *raster1;                 // +0xF4
    char       padF8[0x100 - 0xF8];
    float      aspect;                  // +0x100
    float      ratio;                   // +0x104
    int        width;                   // +0x108
    int        height;                  // +0x10C
    int        depth;                   // +0x110
};
struct SGmViewSlot
{
    char       pad00[0x60];
    RwRaster  *raster0;                 // +0x60 (+0xF0 in the manager)
    RwRaster  *raster1;                 // +0x64
    char       pad68[0x70 - 0x68];
    float      aspect;                  // +0x70
    float      ratio;                   // +0x74
    int        width;                   // +0x78
    int        height;                  // +0x7C
    int        depth;                   // +0x80
    char       pad84[0xA0 - 0x84];
};
// View slot n is this + 0x90 + n*0xA0; the fields above are named for slot 0 and reached through
// `this + n*0xA0`.

// FUNCTION: 0x0002f380 (NONMATCHING regalloc/scheduling of the view-slot base and raster loads; tried: raw offsets, SGmView at this, int-arithmetic slot address, flag store last (57->53), SGmViewSlot array at this+0x90 (53->36); esc154: the slot written out at every use, `((SGmViewSlot *)(self + 0x90))[view].f`, gives the game's base ESI = this + view*0xA0 with +0x90 folded into each displacement (36 -> 17; a `views` array-pointer local stays 36); left: the tail schedule (game: h store and depth load before `xor eax,eax; test ebp,ebp`, ours after; flag first 27, `view ? 1 : 0` and re-reading +0x374 17); best score 17)
// Sets up view `view`'s sub-rasters (the full back buffer, plus the second one if present) and
// records its size, aspect ratios and depth value; remembers whether it is a split (non-zero) view.
void CGraphicsManager::SetView(int view)
{
    char *self = (char *)this;
    RwRect rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = *(int *)(self + 0x00);
    rect.h = *(int *)(self + 0x04);
    float aspect, ratio;
    if (self[0x0D]) {
        ratio = 16.0f / 9.0f;
        aspect = 1.2f;
    } else {
        ratio = 4.0f / 3.0f;
        aspect = 1.0f;
    }
    RwRasterSubRaster(((SGmViewSlot *)(self + 0x90))[view].raster0, *(RwRaster **)(self + 0x370), &rect);
    RwRaster *second = *(RwRaster **)(self + 0x374);
    if (second)
        RwRasterSubRaster(((SGmViewSlot *)(self + 0x90))[view].raster1, second, &rect);
    ((SGmViewSlot *)(self + 0x90))[view].width = rect.w;
    ((SGmViewSlot *)(self + 0x90))[view].height = rect.h;
    ((SGmViewSlot *)(self + 0x90))[view].depth = *(int *)(self + 0x390);
    ((SGmViewSlot *)(self + 0x90))[view].ratio = ratio;
    ((SGmViewSlot *)(self + 0x90))[view].aspect = aspect;
    *(int *)(self + 0x50) = (view != 0);
}

// FUNCTION: 0x0002f480 ?SetSplitViews@CGraphicsManager@@QAEXXZ (NONMATCHING frame/scheduling only, ~80 diff lines: logic, constants, call order and slot offsets match; the game keeps ratio/aspect at [esp+4]/[esp+8] and rects at [esp+0xc]/[esp+0x1c], zeroes first.x/y before the branch with no push edi, and stores the aspect before the depth in view 0; ours pushes edi earlier and orders the locals differently; tried: rect declaration order, float locals first, RwRect[2] array (best), x/y store order)
// Sets up the two split-screen views (slots 0 and 1): the screen is halved (top/bottom when the
// split flag at +0x0F is clear, left/right otherwise), both views take the same sub-rasters of the
// back buffer and the aspect/ratio pair of the half-screen shape (4:3 or 16:9 source).
void CGraphicsManager::SetSplitViews()
{
    char *self = (char *)this;
    RwRect rects[2];
    RwRect &first = rects[0];
    RwRect &second = rects[1];
    first.x = 0;
    first.y = 0;
    float ratio, aspect;
    if (!self[0x0F]) {
        int w = *(int *)(self + 0x00);
        int h = *(int *)(self + 0x04);
        int half = h / 2;
        first.w = w;
        first.h = half;
        second.x = 0;
        second.y = half;
        second.w = w;
        second.h = h - half;
        if (self[0x0D]) {
            ratio = 3.5555556f;
            aspect = 1.62f;
        } else {
            ratio = 2.6666667f;
            aspect = 1.35f;
        }
    } else {
        int w = *(int *)(self + 0x00);
        int h = *(int *)(self + 0x04);
        int half = w / 2;
        first.w = half;
        first.h = h;
        second.x = half;
        second.y = 0;
        second.w = w - half;
        second.h = h;
        if (self[0x0D]) {
            ratio = 0.8888889f;
            aspect = 0.75f;
        } else {
            ratio = 0.6666667f;
            aspect = 0.55f;
        }
    }
    SGmView *v1 = (SGmView *)self;
    RwRasterSubRaster(v1->raster0, *(RwRaster **)(self + 0x370), &first);
    RwRaster *back = *(RwRaster **)(self + 0x374);
    if (back)
        RwRasterSubRaster(v1->raster1, back, &first);
    v1->width = first.w;
    v1->height = first.h;
    v1->depth = *(int *)(self + 0x390);
    v1->ratio = ratio;
    v1->aspect = aspect;
    SGmView *v2 = (SGmView *)(self + 0xA0);
    RwRasterSubRaster(v2->raster0, *(RwRaster **)(self + 0x370), &second);
    back = *(RwRaster **)(self + 0x374);
    if (back)
        RwRasterSubRaster(v2->raster1, back, &second);
    v2->width = second.w;
    v2->height = second.h;
    v2->depth = *(int *)(self + 0x390);
    v2->ratio = ratio;
    v2->aspect = aspect;
    *(int *)(self + 0x50) = 2;
}

// FUNCTION: 0x00030120
// Turns the file offsets of a freshly loaded set into pointers.
void SBlurSet::Relocate()
{
    partsOff += (int)this;
    for (int i = 0; i < count; i++) {
        SBlurPart *e = (SBlurPart *)((char *)parts + i * 0x1c);
        e->off_c += (int)e;
    }
}

// SBlurSet::Relocate's body for one table entry, inlined three times by RelocateBlurFile.
static __forceinline void RelocateEntry(SBlurFile *file, SBlurSet **slot)
{
    if (*slot) {
        SBlurSet *set = (SBlurSet *)((char *)*slot + (int)file);
        *slot = set;
        set->partsOff += (int)set;
        for (int i = 0; i < set->count; i++) {
            SBlurPart *e = (SBlurPart *)((char *)set->parts + i * 0x1c);
            e->off_c += (int)e;
        }
    }
}

// FUNCTION: 0x00031010
// Turns the file offsets of a freshly loaded blur file into pointers (file = EBX).
void RelocateBlurFile(SBlurFile *file)
{
    if (file->mainOff) {
        file->mainSet = (SBlurSet *)((char *)file->mainOff + (int)file);
        file->mainSet->Relocate();
    }
    for (int n = 6; n; n--)
        RelocateEntry(file, &file->setsA[6 - n]);
    for (int n = 3; n; n--)
        RelocateEntry(file, &file->setsB[3 - n]);
    for (int n = 8; n; n--)
        RelocateEntry(file, &file->setsC[8 - n]);
}

// SBlurSet::Relocate expanded in place (FixupLoadedModel inlines it three times).
static __forceinline void RelocateSetInline(SBlurSet *set)
{
    set->partsOff += (int)set;
    for (int i = 0; i < set->count; i++) {
        SBlurPart *e = (SBlurPart *)((char *)set->parts + i * 0x1c);
        e->off_c += (int)e;
    }
}

// A blur file as the model loader sees it: SBlurFile plus the tail that FixupLoadedModel relocates.
struct SModelBlurFile : SBlurFile
{
    struct SData
    {
        unsigned int flags;             // +0x48 / +0x54 (bits 16-18: memory type)
        unsigned int data;              // +0x4C / +0x58 offset from the file, then an address
        char         pad[4];
    } blob[2];
    SBlurSet     set60;                 // +0x60 embedded set
};

// A loaded model block: offsets become pointers (placeholder name; 0x1C8E20 / 0x31010 / 0x159470 are
// the per-block fix-ups).
struct SLoadedModel
{
    char          pad00[0x4C];
    SModelBlurFile *blur[5];            // +0x4C
    CPackedTexture *tex;                // +0x60
    SBlurSet       *setA;               // +0x64
    SBlurSet       *setB;               // +0x68
    char          pad6c[0x1060 - 0x6C];
    int           tab1060[5];           // +0x1060 offsets from +0x1060
    char          pad1074[0x1664 - 0x1074];
    int           tab1664[3][6];        // +0x1664
    char          pad16ac[0x16c0 - 0x16AC];
    char         *list16c0;             // +0x16C0
    char         *p16c4;                // +0x16C4
    signed char   count16c8;            // +0x16C8
    char          pad16c9[0x16dc - 0x16C9];
    CEngineSoundCfg *cfg[2];            // +0x16DC
};

static __forceinline void RelocBlob(SModelBlurFile::SData *b, void *f)
{
    unsigned int d = b->data + (unsigned int)f;
    if ((b->flags & 0x70000) != 0x20000)
        d &= 0x0FFFFFFF;
    b->data = d;
}

// FUNCTION: 0x000310f0
// esc78: the blob fix-up goes through a pointer to the entry (RelocBlob). Indexed `f->blob[k]` fields are
// disjoint to the scheduler, which hoisted blob[1]'s flags load above blob[0]'s store; through a pointer
// it keeps the game's store-then-load order. (The list16c0 SIB pair follows the same edit.)
// Turns the offsets of a freshly loaded model block into pointers (buffer = ESI).
bool FixupLoadedModel(void *buffer)
{
    SLoadedModel *m = (SLoadedModel *)buffer;
    if (m->tex) {
        m->tex = (CPackedTexture *)((char *)m->tex + (int)m);
        m->tex->Fixup();
    }
    for (int n = 0; n < 5; n++) {
        if (m->blur[n]) {
            SModelBlurFile *f = (SModelBlurFile *)((char *)m->blur[n] + (int)m);
            m->blur[n] = f;
            RelocateBlurFile(f);
            RelocBlob(&f->blob[0], f);
            RelocBlob(&f->blob[1], f);
            RelocateSetInline(&f->set60);
        }
    }
    if (m->setA) {
        m->setA = (SBlurSet *)((char *)m->setA + (int)m);
        RelocateSetInline(m->setA);
    }
    if (m->setB) {
        m->setB = (SBlurSet *)((char *)m->setB + (int)m);
        RelocateSetInline(m->setB);
    }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 6; j++)
            if (m->tab1664[i][j])
                m->tab1664[i][j] += (int)m;
    if (m->p16c4)
        m->p16c4 += (int)m;
    if (m->list16c0) {
        m->list16c0 += (int)m;
        for (int i = 0; i < m->count16c8; i++)
            *(int *)(m->list16c0 + i * 12 + 8) += (int)m;
    }
    int *t = m->tab1060;
    t[0] += (int)t;
    t[1] += (int)t;
    t[2] += (int)t;
    t[3] += (int)t;
    t[4] += (int)t;
    for (int i = 0; i < 2; i++) {
        if (m->cfg[i]) {
            m->cfg[i] = (CEngineSoundCfg *)((char *)m->cfg[i] + (int)m);
            m->cfg[i]->Relocate();
        }
    }
    return true;
}

// FUNCTION: 0x000300a0
// Puts the current part into one of three states (mode 1: half level, 2: 0.6, other: its default).
void SetPartMode(SBlurSet *s, int mode)
{
    signed char c = s->cur;
    if (c < 0)
        return;
    switch (mode) {
    case 1:
        s->parts[c].mode = 3;
        s->parts[s->cur].f4 = 0.5f;
        break;
    case 2:
        s->parts[c].mode = 4;
        s->parts[s->cur].f4 = 0.6f;
        break;
    default:
        s->parts[c].mode = 2;
        s->parts[s->cur].f4 = s->parts[s->cur].f8;
        break;
    }
}

// 0x45BB20..0x45BB8C: constant block written by ResetBlurSlotTable. Placeholder names.
extern int   g_blurTabA;                                // 0x0045BB20
extern int   g_blurTabB;                                // 0x0045BB24
extern float g_blurLevelLo[8];                          // 0x0045BB28
extern float g_blurLevelMid[8];                         // 0x0045BB48
extern float g_blurLevelHi[8];                          // 0x0045BB68
extern float g_blurTabC;                                // 0x0045BB88
extern float g_blurTabD;                                // 0x0045BB8C

// FUNCTION: 0x00030150
// Replaces the -1 ("unset") entries of the six-int slot table with 0, clears its flag byte and
// restores the default level tables.
bool ResetBlurSlotTable(void *table)
{
    int *t = (int *)table;
    for (int i = 0; i < 6; i++)
        if (t[i] == -1)
            t[i] = 0;
    g_blurTabC = 0.225f;
    g_blurTabD = 0.925f;
    g_blurTabA = 0;
    g_blurTabB = 0;
    for (int i = 0; i < 8; i++) {
        g_blurLevelLo[i] = g_k3A69C4;
        g_blurLevelMid[i] = g_k39B2B0;
        g_blurLevelHi[i] = 0.7f;
    }
    *((char *)table + 0x18) = 0;
    return true;
}

// FUNCTION: 0x000302a0 (NONMATCHING scheduling only: the game loads the constant 1.0 first and computes 1-b before the negation (hoisted constant), then 1-d.y before 1-d.z; mine loads 1.0 at its use; tried: float t = 1-b first, e before d, row store orders)
// Builds a 3x3 rotation-like matrix (row 3 zero, the w column left unset) from the direction `n`:
// diagonal 1 - (1 - n) * (1 - b), off-diagonals n * a with alternating signs.
CMatrix BuildDirectionMatrix(const CVec4 *n, float a, float b)
{
    float t = 1.0f - b;
    CVec4 d = (-*n + 1.0f) * t;
    CVec4 e = *n * a;
    CMatrix m;
    m.row[0].x = 1.0f - d.x;
    m.row[0].y = e.z;
    m.row[0].z = -e.y;
    m.row[1].x = -e.z;
    m.row[1].y = 1.0f - d.y;
    m.row[1].z = e.x;
    m.row[2].x = e.y;
    m.row[2].y = -e.x;
    m.row[2].z = 1.0f - d.z;
    m.row[3].v = _mm_setzero_ps();
    return m;
}

// FUNCTION: 0x00031330
HEADER_INLINE(CVec4 TransformDirection(const CMatrix &m, const CVec4 &p))

// FUNCTION: 0x000313e0 (NONMATCHING frame and rep movsd copy match, only the instruction schedule differs: the game hoists the L8/L7/L3 loads and the c1/c2 constants (xmm3/xmm4) to the top and computes the L7/L3/L1 products late; tried: CMatrix with operator= (movaps copy), plain float[16] struct, dead CVec4 for the aligned frame, store orders)
// Builds the symmetric 4x4 matrix of an order-2 spherical-harmonic irradiance fit (Ramamoorthi and
// Hanrahan's constants) from nine coefficients; returns `out`.
CMatrix *BuildBlurMatrix(CMatrix *out, const void *src)
{
    const float *L = (const float *)src;
    const float c1 = 0.429043f, c2 = 0.511664f, c3 = 0.743125f, c4 = 0.886227f, c5 = 0.247708f;
    struct SMat16 { float f[16]; } m;           // plain floats: copied out with rep movsd
    CVec4 unused;                               // dead aligned local: the original frame is `and esp,-16`
    unused.v = _mm_setzero_ps();
    m.f[0] = L[8] * c1;
    m.f[1] = m.f[4] = L[4] * c1;
    m.f[5] = L[8] * -c1;
    m.f[6] = m.f[9] = L[5] * c1;
    m.f[10] = L[6] * c3;
    m.f[11] = m.f[14] = L[2] * c2;
    m.f[2] = m.f[8] = L[7] * c1;
    float c = L[0] * c4 - L[6] * c5;
    m.f[3] = m.f[12] = L[3] * c2;
    m.f[7] = m.f[13] = L[1] * c2;
    m.f[15] = c;
    *(SMat16 *)out = m;
    return out;
}

// FUNCTION: 0x000313a0
// Queues `id` once on the list of slot `slot` and records its value.
void BlurSlotSet(int slot, int id, int value)
{
    if (!g_blurSlotQueued[slot + id * 4]) {
        int n = g_blurSlotCount[slot];
        g_blurSlotList[slot + n * 4] = id;
        g_blurSlotQueued[slot + id * 4] = 1;
        g_blurSlotCount[slot] = n + 1;
    }
    g_blurSlotValue[slot + id * 4] = value;
}

extern void *g_pD3DDevice;              // 0x0035FB48
void D3D_DestroyResource(D3DResource *res);    // 0x0034C750 (resource in EDI)

// FUNCTION: 0x00031800
// (esc123: the D3D refcount release is the compound assignment tested in place,
// `if (((*r2 -= 0x80000) & 0x78ffff) == 0)`, which gives the game's add ecx,-0x80000 / mov eax,ecx.)
// Unbinds the index buffer and both vertex streams and puts the RenderWare stage-0/1 texture
// states back to the plain (untextured) defaults (the d3d8ltcg.lib SetIndices release is inlined).
void ResetBlurDeviceState()
{
    char *dev = (char *)g_pD3DDevice;
    unsigned int *res = *(unsigned int **)(dev + 0xf98);
    if (res) {
        res[2] = *(unsigned int *)(dev + 0x2c);
        unsigned int *r2 = *(unsigned int **)(dev + 0xf98);
        if (((*r2 -= 0x80000) & 0x78ffff) == 0)
            D3D_DestroyResource((D3DResource *)r2);
    }
    *(unsigned int *)(dev + 0xf98) = 0;
    D3DDevice_SetStreamSource(0, NULL, 0);
    D3DDevice_SetStreamSource(1, NULL, 0);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    RwXbSetStageState(0, 0xB, 0);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    RwXbSetRenderState(0x93, 0x900);
}

extern "C" void LightDraw(int a, int b, int c);                                 // 0x1D7D10 (RW draw, cdecl)
void RwXbSetRenderStateOOL(unsigned state, unsigned value);                     // 0x15750 (state=EAX, value=EDX; game/gameobj.cpp)

// The tuning block the graphics manager points to at +0x370 (placeholder names).
struct SBlurTuneTab
{
    char  pad0[8];
    float c[8];                         // +0x08
    float a[8];                         // +0x28
    float b[8];                         // +0x48
    float f68, f6c;                     // +0x68, +0x6C
};

// (esc107: 42 -> 32: the pass-mask test is `(part->mask & (unsigned)arg) & 0xFC` with no byte casts, so the mask
// stays in AX from the `& 2` test (game `mov cl,al`); ours still does the AND in ECX/dword (game CL/byte; byte casts
// on either side re-read the byte: 77-78). f.x/f.y = 1.0f before the if (58) fixes the XMM ties below but moves
// the stores to the top; `float one`, one-expression f.w (56), f.z = d in the arms (73) are worse; best score 32)
// FUNCTION: 0x00031ab0 (NONMATCHING regalloc; stack slots now = game (f.w stored inside each arm, g/env block-scoped, LightDraw arg is the low word of f10: movzx); round 30: the arm-1 store at 0x31C48 is e.w (PS c14.a); left: XMM ties in 1/(1-a)*0.25*b (game 1.0=XMM2, d=XMM1, result XMM0; ours 1.0=XMM1, d=XMM0, result XMM2), mask copy `mov cl,al` (ours re-reads [ebx+0x18]), arm-1 tune pointer reuses ESI; tried: shader handles via g_graphicsManager vs gm, arm order, mask local (worse, before slot fix), local declaration orders, g at function scope, split 1/d*0.25*b (before slot fix); suspect: one-expression `f.w = 1.0f/d*0.25f*b` or a mask local now that slots match; best score 42)
// Draws one part of a blur set: binds its texture, picks the pixel shader and constants by the part's pass mask
// (gm and part on the stack, arg = the pass mask being drawn; ret 0xC).
void __stdcall DrawPart(CGraphicsManager *gmObj, SBlurPart *part, void *arg)
{
    char *gm = (char *)gmObj;
    CTexture *tex = ((CTexture **)(gm + 0x334))[part->mode];
    if (tex)
        g_2dBoundTexture = tex;
    RwXbSetStageState(0, 0xB, 0);
    if (part->mask & 2) {
        RwXbSetRenderState(0x3B, part->f14);
        RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3E8));
    } else if ((part->mask & (unsigned)arg) & 0xFC) {
        RwXbSetRenderState(0x3B, 0);
        RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3EC));
    } else {
        CVec4 e, g, h, v;
        {
            CVec4 env = *(const CVec4 *)((char *)&g_environment + 0x60);
            e.x = env.x;
            e.y = env.y;
            e.z = env.z;
        }
        CVec4 f;
        float d;
        if ((part->mask & 0x300) == 0) {
            RwXbSetRenderStateOOL(0x3B, part->f14);
            float x;
            if (part->f14) {
                RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3E4));
                x = 0.5f;
            } else {
                RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3E0));
                x = (*(SBlurTuneTab **)(gm + 0x370))->c[*(signed char *)(gm + 0x374)];
            }
            e.w = x;                    // c14.a: the paint/reflection weight (0x31C48 stores it while a push is live)
            v = *(const CVec4 *)(gm + 0x360);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            signed char i = *(signed char *)(gm + 0x374);
            d = 1.0f - tune->a[i];
            float r = 1.0f / d;
            float q = r * 0.25f;
            f.w = q * tune->b[i];
        } else {
            g.x = 0.0f;
            g.y = 0.0f;
            g.z = 0.0f;
            g.w = part->f4;
            RwXbSetRenderState(0x3B, 1);
            BlurSlotSet(0, 0xB, 4);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3D8));
            D3DDevice_SetPixelShaderConstant(0xD, &g, 1);
            LightDraw(6, (unsigned short)part->f10, part->off_c);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3DC));
            v = *(const CVec4 *)(gm + 0x350);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            d = 1.0f - tune->f68;
            float r = 1.0f / d;
            float q = r * 0.25f;
            f.w = q * tune->f6c;
            e.w = 0.8f;
        }
        f.x = 1.0f;
        f.y = 1.0f;
        f.z = d;
        D3DDevice_SetVertexShaderConstant1(0x6F, &v);
        D3DDevice_SetPixelShaderConstant(0xE, &e, 1);
        D3DDevice_SetPixelShaderConstant(0xF, &f, 1);
        h.x = 0.0f;
        h.y = 0.0f;
        h.z = 0.0f;
        h.w = g_blurConst;
        D3DDevice_SetPixelShaderConstant(3, &h, 1);
    }
    LightDraw(6, (unsigned short)part->f10, part->off_c);
}

// FUNCTION: 0x00031e10
// Draws every part of the set whose pass mask intersects `mask`.
void __stdcall DrawBlurParts(const CMatrix *view, SBlurSet *set, CGraphicsManager *gm, int unused1,
                             float unused2, unsigned short mask, void *arg)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    SetBlurConstants(view);
    RwXbSetVertexShader(*(unsigned long *)((char *)&g_graphicsManager + 0x3D0));
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & mask) != 0)
            DrawPart(gm, &set->parts[i], arg);
    }
}

// FUNCTION: 0x000315c0 (NONMATCHING the game loads all four rows of the 0x313E0 result into XMM0-3 before any scale and stores them back ascending; ours copies and scales row by row (store after each load); scale is re-stored per use to a temp in both; tried: CMatrix-returning stand-in (slot pushed), pointer stand-in with m=*p / in-place p->row, descending row order (77), copy into temp t then m=t (98), CVec4 row locals (223), ascending row order after m=*p (57, best); suspect: copy-assign scheduling of the CMatrix operator=; best score 57)
// Sets up the blur geometry: the shader constant block at c0x60 is the source's matrix scaled by
// `scale`, and the object's two vertex buffers are bound to streams 0 and 1.
void __stdcall SetBlurGeometry(SBlurGeometry *geo, const SBlurGeometrySrc *src, float constant, float scale)
{
    g_blurConst = constant;
    CMatrix m;
    const CMatrix *p = BuildBlurMatrix(&m, (const char *)src + 0x5C);
    m = *p;
    m.row[0] *= scale;
    m.row[1] *= scale;
    m.row[2] *= scale;
    m.row[3] *= scale;
    D3DDevice_SetVertexShaderConstant4(0x60, &m);
    D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)((char *)geo + 0x48), 0x18);
    D3DDevice_SetStreamSource(1, (D3DVertexBuffer *)((char *)geo + 0x54), 8);
}

// The lighting block 0x31690 fills: four of the graphics manager's words copied to +0x338 (the
// game's g_modelBlurState, 0x004D6C90; the vehicle model TU sees its own view of it).
struct SModelBlurLights
{
    char  pad0[0x338];
    DWORD lights[4];                                    // +0x338
};
extern void *g_blurStageTex;                            // 0x004D6C00

// FUNCTION: 0x00031690
// Sets the render and texture-stage states of the model-blur pass, loads the manager's colour
// block into pixel constant 0x6C and copies four of its words into `s` (this in EDI).
void SetupModelBlur(SModelBlurLights *s)
{
    CVec4 colour = *(const CVec4 *)((char *)&g_graphicsManager + 0x660);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x40, 1);
    g_rwXbStageTexture[1] = g_blurStageTex;
    D3DDevice_SetVertexShaderConstant1(0x6C, &colour);
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    const DWORD *gm = (const DWORD *)&g_graphicsManager;
    s->lights[0] = gm[0x44 / 4];
    s->lights[1] = gm[0x38 / 4];
    s->lights[2] = gm[0x3C / 4];
    s->lights[3] = gm[0x40 / 4];
}

// FUNCTION: 0x00031920
// (the two transposes are XGMatrixTranspose inlined from xgraphicsltcg.lib: p230 found the exact register shape this way)
// Pushes the view's rotation/translation (w column forced to 0,0,0,1) and its product with the
// manager's matrix at +0x580 to vertex constants 0x70 and 0x74, both transposed (view in EAX).
void SetBlurConstants(const CMatrix *view)
{
    float m[16];
    m[0] = view->row[0].x;  m[1] = view->row[0].y;  m[2] = view->row[0].z;  m[3] = 0.0f;
    m[4] = view->row[1].x;  m[5] = view->row[1].y;  m[6] = view->row[1].z;  m[7] = 0.0f;
    m[8] = view->row[2].x;  m[9] = view->row[2].y;  m[10] = view->row[2].z; m[11] = 0.0f;
    m[12] = view->row[3].x; m[13] = view->row[3].y; m[14] = view->row[3].z; m[15] = 1.0f;
    XGMATRIX product;
    XGMatrixMultiply(&product, (XGMATRIX *)m, (XGMATRIX *)((char *)&g_graphicsManager + 0x580));
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);
    XGMatrixTranspose(&product, &product);
    D3DDevice_SetVertexShaderConstant4(0x70, &product);
    D3DDevice_SetVertexShaderConstant4(0x74, m);
}

// FUNCTION: 0x00031e70
// Draws the parts of a set that intersect `mask` with a palette of `count` matrices: each matrix is transposed and its
// first three rows go to vertex constants 0xA7.. (D3DDevice_SetVertexShaderConstant inlined from d3d8ltcg), then
// constants 0xA4..0xA6 get an identity 3x4. view in EAX, count in ECX; the rest on the stack (ret 0x1C).
void __stdcall DrawBlurPartsSkinned(const CMatrix *view, int count, CGraphicsManager *gm, int unused1, SBlurSet *set,
                                    float unused2, unsigned short mask, void *arg, const CMatrix *matrices)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    CONV_STACK(set);
    SetBlurConstants(view);
    RwXbSetVertexShader(*(unsigned long *)((char *)&g_graphicsManager + 0x3D4));
    CVec4 palette[8 * 3];
    CVec4 t[4];
    for (int i = 0; i < count; i++) {
        XGMatrixTranspose((XGMATRIX *)t, (const XGMATRIX *)&matrices[i]);       // xgraphicsltcg.lib, inlined by LTCG
        palette[i * 3 + 0].v = t[0].v;
        palette[i * 3 + 1].v = t[1].v;
        palette[i * 3 + 2].v = t[2].v;
    }
    D3DDevice_SetVertexShaderConstant(0x47, palette, count * 3);
    CVec4 ident[3];
    ident[0].v = _mm_setzero_ps();
    ident[1].v = _mm_setzero_ps();
    ident[2].v = _mm_setzero_ps();
    ident[0].x = 1.0f;
    ident[1].y = 1.0f;
    ident[2].z = 1.0f;
    D3DDevice_SetVertexShaderConstant(0x44, ident, 3);
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & mask) != 0)
            DrawPart(gm, &set->parts[i], arg);
    }
}

// ---- 0x303D0 DrawModelAtLod (draft from the disassembly, mvp_loop25; harness-visible since p523) ----
// Draws a car model: picks the nearest present LOD object (model+0x4C, five slots), binds its geometry and
// palette, draws the body (tilted by the two BuildDirectionMatrix rotations at placement+0x44..0x50), then
// for damage-skinned cars (block+0x101B) the body panels far-to-near, the shell, then the wheels (blur
// set chosen by wheel spin) and the attached/detached parts. lod in EAX in the original; ret 0xC.
// placement = car+0x10 (matrix, +0x40 model, +0x44..0x50 tilt, +0x58 pass byte, +0x59 palette index,
// +0x5B in-frustum), block = car+0x90 (+0x000 wheel matrices, +0x180 panel matrices, +0x4AC/+0x4B2 wheel/
// panel states, +0x4E8 wheel spin, +0x500 skin matrices, +0x1014 part mode, +0x101B skinned, +0x1022/+0x1023
// detached flags, +0x1024 attached part list).
// Not drafted: the detached-part pool walk at 0x71E690 (64 x 0x4E0, g_maskB bits; the block+0x1023 == 1 or
// block+0x1022 branch); those parts are not drawn.
// B3_MVP_CAR_CULL_WORKAROUND: the body draw's CULLMODE 0x900/0x901 becomes 0, like render_009's
// B3_MVP_CULL_WORKAROUND (winding flip under investigation). Round 26: OFF (test whether the original
// 0x900/0x901 culling is right for cars too, as round 24 found for the road).
// #define B3_MVP_CAR_CULL_WORKAROUND 1
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_currentView
extern float g_worldTime;                    // 0x0060EA20
struct CModelBlurState;
template <class T> static inline T &MvpF(const void *p, int off) { return *(T *)((char *)p + off); }

static void Mvp_DrawParts(const CMatrix *view, SBlurSet *set, void *state, int pass, unsigned short mask, void *arg)
{
    DrawBlurParts(view, set, (CGraphicsManager *)state, (pass == 1) ? 2 : 0, 1.0f, mask, arg);   // ((p != 1) - 1) & 2
}

// esc44: DrawModelAtLod is an aligned (`and esp,-16`) caller; calling DrawBlurPartsSkinned 0x31E70 directly from it moved
// the callee's matrix (EAX) to the stack and cost its match. The wrapper holds no aligned object.
static __forceinline void SkinnedDraw(const CMatrix *view, int count, CGraphicsManager *gm, int unused1, SBlurSet *set,
                                      float unused2, unsigned short mask, void *arg, const CMatrix *matrices)
{
    DrawBlurPartsSkinned(view, count, gm, unused1, set, unused2, mask, arg, matrices);
}

// FUNCTION: 0x000303d0 (NONMATCHING not compared line by line yet: the detached-part pool walk at 0x71E690 is not written and the fields are raw MvpF offsets)
// TODO(merge): the placement/block/model records have no struct yet; MvpF reads them by offset.
void __stdcall DrawModelAtLod(int lod, CModelBlurState *stateArg, CMatrix *placement, void *block)
{
    char *state = (char *)stateArg;
    char *pl = (char *)placement;
    char *blk = (char *)block;
    char *model = MvpF<char *>(pl, 0x40);
    MvpF<void *>(state, 0x370) = &g_blurTabA;
    void *arg = (void *)(unsigned)(unsigned short)(MvpF<unsigned char>(pl, 0x58) & 0xFC);
    MvpF<char>(state, 0x374) = MvpF<char>(pl, 0x59);
    CMatrix M = *placement;
    if (!MvpF<char>(pl, 0x5B) && !MvpF<char>(blk, 0x1022))
        return;
    char **tbl = (char **)(model + 0x4C);
    char *lo = tbl[lod];
    while (!lo && lod < 4)
        lo = tbl[++lod];
    while (!lo && lod > 0)
        lo = tbl[--lod];
    if (!lo)
        return;

    float c = 1.0f, scale = 1.0f;
    if (MvpF<char>(blk, 0x101B))
        c = 1.0f - MvpF<float>(blk, 0x370) * 0.6f;
    if (MvpF<unsigned char>(blk, 0x1015) & 0x10) {
        float t = g_worldTime - MvpF<float>(blk, 0x100C);
        if (t > 0.4f) {
            scale = 0.25f;
            c *= 0.1f;
        } else {
            scale = 1.0f - t * 1.875f;
            c = (1.0f - t * 2.25f) * c;
        }
    }
    SetBlurGeometry((SBlurGeometry *)lo, (const SBlurGeometrySrc *)pl, c, scale);
    char *pal = MvpF<char *>(model, 0x60);
    if (pal) {
        MvpF<char *>(state, 0x334) = pal;
        int idx = MvpF<signed char>(pl, 0x59);
        if (idx < MvpF<unsigned char>(pal, 0x69))
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14 + idx * 4));
        else
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14));
    } else {
        MvpF<char *>(state, 0x334) = 0;
    }
    SetPartMode(MvpF<SBlurSet *>(lo, 0), MvpF<unsigned char>(blk, 0x1014));
    static const __declspec(align(16)) float kAxisZ[4] = { 0.0f, 0.0f, 1.0f, 0.0f };   // 0x3FB780
    static const __declspec(align(16)) float kAxisX[4] = { 1.0f, 0.0f, 0.0f, 0.0f };   // 0x3FB770
    CMatrix r1;
    r1 = BuildDirectionMatrix((const CVec4 *)kAxisZ, MvpF<float>(pl, 0x44), MvpF<float>(pl, 0x48));
    CMatrix T = r1 * M;
    CMatrix r2;
    r2 = BuildDirectionMatrix((const CVec4 *)kAxisX, MvpF<float>(pl, 0x4C), MvpF<float>(pl, 0x50));
    T = r2 * T;
    M = T;
    signed char vis = MvpF<signed char>(pl, 0x5B);
    if (vis) {
#ifdef B3_MVP_CAR_CULL_WORKAROUND
        RwXbSetRenderState(0x93, 0);
#else
        RwXbSetRenderState(0x93, MvpF<char>(state, 0x375) ? 0x901 : 0x900);
#endif
        if (MvpF<char>(blk, 0x101B))
            SkinnedDraw(&M, 8, (CGraphicsManager *)state, (vis == 1) ? 2 : 0, MvpF<SBlurSet *>(lo, 0), 1.0f,
                                 0xFF, arg, (const CMatrix *)(blk + 0x500));
        else
            Mvp_DrawParts(&M, (SBlurSet *)(lo + 0x60), state, vis, 0x3FF, arg);
    }
    RwXbSetRenderState(0x93, 0);
    if (MvpF<char>(blk, 0x101B)) {
        const CVec4 cam = MvpF<CVec4>(MvpF<char *>(g_currentView, 0x68), 0x30);
        int n = MvpF<signed char>(model, 0xC);
        CMatrix parts[8];
        float dist[8];
        signed char order[8];
        for (int i = 0; i < n; i++) {
            const CMatrix *src = (const CMatrix *)(blk + 0x180 + i * 0x40);
            if (MvpF<signed char>(blk, 0x4B2 + i) < 3)
                parts[i] = *src * M;
            else
                parts[i] = *src;
        }
        for (int i = 0; i < n; i++) {
            float dx = parts[i].row[3].x - cam.x, dy = parts[i].row[3].y - cam.y, dz = parts[i].row[3].z - cam.z;
            dist[i] = dx * dx + dy * dy + dz * dz;
            order[i] = (signed char)i;
        }
        for (int i = 0; i < n; i++)                                  // farthest first
            for (int j = i + 1; j < n; j++)
                if (dist[j] > dist[i]) {
                    float f = dist[i]; dist[i] = dist[j]; dist[j] = f;
                    signed char o = order[i]; order[i] = order[j]; order[j] = o;
                }
        for (int k = 0; k < n; k++) {
            int idx = order[k];
            signed char s = MvpF<signed char>(blk, 0x4B2 + idx);
            int pass;
            if (s == 3)
                pass = 1;
            else if (s == 4)
                continue;
            else
                pass = MvpF<signed char>(pl, 0x5B);
            SBlurSet *set = MvpF<SBlurSet *>(lo, 4 + idx * 4);
            SetPartMode(set, MvpF<unsigned char>(blk, 0x1014));
            if (!pass)
                continue;
            if (MvpF<char>(blk, 0x101C + idx))
                SkinnedDraw(&parts[idx], 2, (CGraphicsManager *)state, (pass == 1) ? 2 : 0, set, 1.0f, 0x3FF,
                                     arg, (const CMatrix *)(blk + (idx + 0x12) * 0x80));
            else
                Mvp_DrawParts(&parts[idx], set, state, pass, 0x3FF, arg);
        }
        vis = MvpF<signed char>(pl, 0x5B);
        if (vis) {
            M = T;
            if (MvpF<char>(blk, 0x101B))
                SkinnedDraw(&M, 8, (CGraphicsManager *)state, (vis == 1) ? 2 : 0, MvpF<SBlurSet *>(lo, 0),
                                     1.0f, 0x300, arg, (const CMatrix *)(blk + 0x500));
            else
                Mvp_DrawParts(&M, MvpF<SBlurSet *>(lo, 0), state, vis, 0x300, arg);
        }
    }
    // Wheels: the plain placement, each wheel's blur set chosen by its spin.
    M = *placement;
    int nw = MvpF<signed char>(model, 0xD);
    for (int i = 0; i < nw; i++) {
        int pass = MvpF<signed char>(pl, 0x5B);
        CMatrix W = *(const CMatrix *)(blk + i * 0x40);
        if (MvpF<char>(blk, 0x4AC + i) == 3)
            pass = 1;
        else
            W = W * M;
        float spin = fabsf(MvpF<float>(blk, 0x4E8 + i * 4));
        int sel = 0;
        if (spin > 50.0f && MvpF<void *>(lo, 0x24))
            sel = 2;
        else if (spin > 25.0f && MvpF<void *>(lo, 0x20))
            sel = 1;
        if (pass)
            Mvp_DrawParts(&W, MvpF<SBlurSet *>(lo, 0x1C + sel * 4), state, pass, 0x3FF, arg);
    }
    if (!MvpF<void *>(model, 0x16C0))
        return;
    if (MvpF<char>(blk, 0x1023) == 1 || MvpF<char>(blk, 0x1022))
        return;                                                     // detached-part pool: not drafted
    int vis2 = MvpF<signed char>(pl, 0x5B);
    char *att = MvpF<char *>(blk, 0x1024);
    if (!vis2)
        return;
    for (int i = 0; i < MvpF<signed char>(att, 0); i++) {
        char *e = MvpF<char *>(att, 8) + i * 0x50;
        CMatrix W = *(const CMatrix *)(e + 0x10) * M;
        Mvp_DrawParts(&W, MvpF<SBlurSet *>(lo, 0x28 + MvpF<signed char>(e, 0xC) * 4), state, vis2, 0x3FF, arg);
        att = MvpF<char *>(blk, 0x1024);
    }
}

// ---- 0x2F650 RenderLoadingFrame (MVP draft from the disassembly, mvp_loop33; NONMATCHING, not a harness target) ----
// The boot/load screen: main() calls it with -1 in its LoadStep loop, C_vt_003AC014 (0x77B96) with a progress
// value. It clears the frame, polls the pad (when g_game+0x2CE62 and not g_fe_5A3749), opens the view
// (RenderWater(0)), draws "LOADING" and a 160x15 progress bar at (240,420) of the 640x480 layout with two
// gradient rules at y 205 and 260, then closes the view. The bar fill (0x75479C) creeps by 0.01 per frame up to
// 0.75 when no progress is passed. Before this draft it was a trap: the load loop presented never-drawn frames,
// and xemu ran the whole guest ~40x slower until the first movie frame (mvp_loop33: 30-60 s of black boot).
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/raceobj.h"
#include "render/graphicsmgr.h"

extern bool g_loadingFrameDrawn;        // 0x004D6B30
extern bool g_fe_5A3749;                // 0x005A3749
extern CFont *g_font;                   // 0x004D6180 (g_graphicsManager+0x10)
void DrawFeColouredQuad(const CVec2 *corners, const CVec2 *origin, int count, const CVec4 *colours); // 0x001C7EC0
void Flush2D();                         // 0x001C69C0

static float s_loadingProgress;         // 0x0075479C (bar fill, 0..1 of the 160-unit bar)

static CVec4 Mvp_LoadingColour(float r, float g, float b, float a)
{
    CVec4 c;
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
    return c;
}

// FUNCTION: 0x0002f650 ?RenderLoadingFrame@@YGXM@Z (NONMATCHING ~298 diff lines: the game guards its function statics with the bits of 0x754C30 and builds the colours/rects as XMM locals (frame 0xA8, ours 0xC8); statics are plain initialised here; not tuned)
void __stdcall RenderLoadingFrame(float progress)
{
    // 0x754C00..0x754C2C: function statics, first-use guarded by the bits of 0x754C30. Only the scale
    // (0x754C28/2C = 1.0, 0.9) and the bar's left edge (0x754C00 = 240) are read here.
    static float s_scaleX = 1.0f, s_scaleY = 0.9f;  // 0x00754C28, 0x00754C2C
    static float s_barX = 240.0f;                   // 0x00754C00
    const float sx = s_scaleX, sy = s_scaleY;
    const CVec2 origin(0.0f, 0.0f);

    if (progress > 0.0f)
        s_loadingProgress = progress;
    if (*((bool *)&g_game + 0x2CE62) && !g_fe_5A3749)
        g_game.input.Poll();
    D3DDevice_Clear(0, 0, 0xF3, 0, 1.0f, 0);
    g_loadingFrameDrawn = true;
    g_graphicsManager.RenderWater(0);
    HudBeginBatch();

    const CVec4 blue = Mvp_LoadingColour(0.36f, 0.6f, 0.75f, 1.0f);     // 0x3B2020.. text and bar highlight
    const CVec4 frame = Mvp_LoadingColour(0.62f, 0.769f, 0.969f, 1.0f); // bar outline
    const CVec4 black = Mvp_LoadingColour(0.0f, 0.0f, 0.0f, 1.0f);
    const CVec4 dark = Mvp_LoadingColour(0.0f, 0.0f, 0.1f, 1.0f);       // bar shadow

    float y = 210.0f * sy;
    float size = 40.0f * sy;
    float w = HudFontTextWidth(g_font, (const unsigned short *)L"LOADING");
    DrawFontString(g_font, L"LOADING", (320.0f - w * size * 0.5f) * sx, y, size, &blue.x);

    CVec2 r[4];
    r[0].x = s_barX * sx;                   r[0].y = 420.0f * sy;
    r[1].x = (s_barX + 160.0f) * sx;        r[1].y = 435.0f * sy;
    Draw2DFlatRects(r, &frame, &origin, 1);
    r[0].x = (1.0f / sx + s_barX) * sx;     r[0].y = (1.0f / sy + 420.0f) * sy;
    r[1].x = (s_barX + 160.0f - 1.0f / sx) * sx;
    r[1].y = (435.0f - 1.0f / sy) * sy;
    Draw2DFlatRects(r, &black, &origin, 1);

    // The fill: two gradient strips meeting at y 423.75 (shadow -> highlight -> shadow).
    float x0 = (2.0f / sx + s_barX) * sx;
    float xp = ((160.0f - (1.0f / sx) * 4.0f) * s_loadingProgress + 2.0f / sx + s_barX) * sx;
    float yTop = (2.0f / sy + 420.0f) * sy;
    float yMid = 423.75f * sy;
    float yBot = (435.0f - 2.0f / sy) * sy;
    CVec4 c[4];
    r[0].x = x0; r[0].y = yTop; r[1].x = x0; r[1].y = yMid;
    r[2].x = xp; r[2].y = yTop; r[3].x = xp; r[3].y = yMid;
    c[0] = dark; c[1] = blue; c[2] = dark; c[3] = blue;
    DrawFeColouredQuad(r, &origin, 4, c);
    r[0].y = yMid; r[1].y = yBot; r[2].y = yMid; r[3].y = yBot;
    c[0] = blue; c[1] = dark; c[2] = blue; c[3] = dark;
    DrawFeColouredQuad(r, &origin, 4, c);

    // Two 2-unit rules across the screen at y 205 and 260 (0x3C84D0/D4), fading in to the centre.
    static const float ruleY[2] = { 205.0f, 260.0f };
    for (int half = 0; half < 2; half++) {
        float xa = half ? 320.0f * sx : 0.0f * sx;
        float xb = half ? 640.0f * sx : 320.0f * sx;
        if (half) {
            c[0] = blue; c[1] = blue; c[2] = dark; c[3] = dark;
        } else {
            c[0] = dark; c[1] = dark; c[2] = blue; c[3] = blue;
        }
        for (int k = 0; k < 2; k++) {
            r[0].x = xa; r[0].y = ruleY[k] * sy;
            r[1].x = xa; r[1].y = (ruleY[k] + 2.0f) * sy;
            r[2].x = xb; r[2].y = ruleY[k] * sy;
            r[3].x = xb; r[3].y = (ruleY[k] + 2.0f) * sy;
            DrawFeColouredQuad(r, &origin, 4, c);
        }
    }

    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    RwCameraEndUpdate(*(RwCamera **)((char *)g_currentView + 0x58));
    g_currentView = 0;
    g_currentView2 = 0;
    if (s_loadingProgress < 0.75f)
        s_loadingProgress += 0.01f;
}

// ---- p425_net: 0x314F0 sits in this TU's range (config/tu_split.csv) but belongs to the traffic renderer ----
#include "cg1/math_001.h"                   // SphereInFrustum, CFrustumPlanes

// FUNCTION: 0x000314f0
// Traffic car draw prep (view = the car's draw view at car+0x1360 in EDI, flag block = car+0x13E0 pushed): the
// frustum test of the view's bounding sphere (view+0x30, radius = model+0x14) goes to view+0x5B, and the flag
// block's byte +0x1022 says whether any of the model's wheels (+0x4B2 list, count model+0xC) or parts (+0x4AC
// list, count model+0xD) shows state 3. Callers: CB3TrafficSystem::Render 0x1A4D16, 0x1AB02A.
void __stdcall PrepareTrafficView(char *view, char *flags)
{
    char *model = *(char **)(view + 0x40);
    CVec4 sphere;
    sphere.x = *(float *)(view + 0x30);
    sphere.y = *(float *)(view + 0x34);
    sphere.z = *(float *)(view + 0x38);
    sphere.w = *(float *)(model + 0x14);
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)((char *)&g_graphicsManager + 0x680));
    unsigned char any = 0;
    for (int j = 0; j < *(signed char *)(model + 0xC); j++) {
        if (flags[0x4B2 + j] == 3) {
            any = 1;
            break;
        }
    }
    for (int j = 0; j < *(signed char *)(model + 0xD); j++) {
        if (flags[0x4AC + j] == 3) {
            any = 1;
            break;
        }
    }
    view[0x5B] = vis;
    flags[0x1022] = any;
}
