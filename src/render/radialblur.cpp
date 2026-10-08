// radialblur (config/tu_split.csv tu 58, 0x2EBE0-0x32020, .CRT$XCU segment 52): render-part sets
// and view set-up of the speed/crash blur passes. Only the small helpers are decompiled so far.
// Not decompiled: 0x318E0 is not a function start (the config/ctxpack extent is a false start: the
// bytes are the tail of the code before 0x31914 that begins mid-instruction at 0x318DF).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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

// FUNCTION: 0x0002ebe0 (NONMATCHING only scheduling: the original stores f1c before `push esi`, stores the mask right after Find and f84 before f90/f94; mine moves `push esi` earlier and delays the mask and f84 stores; tried: CVec4 ctor/setzero/local zero, g_audioTime escaped, _stricmp stand-in clobbering XMM)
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

// FUNCTION: 0x0002ecc0 (NONMATCHING only scheduling: the game computes `lea eax,[ebp+0x48]` after the tan multiply and stores x through EAX, and stores the 30.0 at +0x6C before loading the camera for SetNearClip; mine stores x directly then leas, and loads the camera first; tried: RwV2d window/recip struct, separate pointers, pointer declared before/after x, y stored through a raw offset)
// Creates the manager's render targets (the full-size one at +0x310; the views at +0x90 and +0x130 are created
// empty) and gives them a 15 degree view window with near 0.5 / far 10000. gm is the manager (+0x00 width, +0x04
// height, +0x08 depth).
void __stdcall CreateEffectTargets(CGraphicsManager *gm)
{
    char *self = (char *)gm;
    CRenderTarget *main = (CRenderTarget *)(self + 0x310);
    main->Create(*(int *)(self + 0x00), *(int *)(self + 0x04), *(int *)(self + 0x08));
    main->m_90 = 1.0f;
    CRenderTarget *a = (CRenderTarget *)(self + 0x90);
    a->Create(0, 0, 0);
    a->m_90 = 1.0f;
    CRenderTarget *b = (CRenderTarget *)(self + 0x130);
    b->Create(0, 0, 0);
    b->m_90 = 1.0f;
    RwV2d *recip = (RwV2d *)((char *)main + 0x50);           // CRenderTarget +0x48 view window, +0x50 its reciprocal
    float x = main->m_viewScale * Tan(0.261799f);
    RwV2d *window = (RwV2d *)((char *)main + 0x48);
    window->x = x;
    float y = x / main->m_aspect;
    *(float *)((char *)main + 0x4C) = y;
    recip->x = 1.0f / x;
    recip->y = 1.0f / y;
    RwCameraSetViewWindow(main->m_camera, window);
    *(float *)&main->m_6C = 30.0f;
    main->SetNearClip(0.5f);
    main->SetFarClip(10000.0f);
    a->SetNearClip(0.5f);
    a->SetFarClip(10000.0f);
    b->SetNearClip(0.5f);
    b->SetFarClip(10000.0f);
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
    v->t68[1] = 30.0f;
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
// View slot n is this + 0x90 + n*0xA0; the fields above are named for slot 0 and reached through
// `this + n*0xA0`.

// FUNCTION: 0x0002f380 (NONMATCHING scheduling/regalloc only: the game computes this+view*0xA0 into ESI before the first push and loads the raster fields early, stores w,h,depth then the flag in EAX; mine loads fields late, flag in ECX, flag store after depth; tried: raw offsets, SGmView struct at this+0x90 and at this, locals for second raster, flag/store order variants)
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
    SGmView *v = (SGmView *)(self + view * 0xA0);
    RwRasterSubRaster(v->raster0, *(RwRaster **)(self + 0x370), &rect);
    RwRaster *second = *(RwRaster **)(self + 0x374);
    if (second)
        RwRasterSubRaster(v->raster1, second, &rect);
    v->width = rect.w;
    v->height = rect.h;
    v->depth = *(int *)(self + 0x390);
    *(int *)(self + 0x50) = (view != 0);
    v->ratio = ratio;
    v->aspect = aspect;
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

// FUNCTION: 0x000310f0 (NONMATCHING one swap: the game stores blob[0].data before loading blob[1].flags, ours loads flags first; tried: char* data, unsigned data, 2-iteration loop, pointer b, forceinline helper)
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
            for (int k = 0; k < 2; k++) {
                SModelBlurFile::SData *b = &f->blob[k];
                unsigned int d = b->data + (unsigned int)f;
                if ((b->flags & 0x70000) != 0x20000)
                    d &= 0x0FFFFFFF;
                b->data = d;
            }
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
        g_blurLevelLo[i] = 0.1f;
        g_blurLevelMid[i] = 0.35f;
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

// FUNCTION: 0x00031800 (NONMATCHING the game inlines a release of the object at device+0xF98 (data=[dev+0x2c], refcount -0x80000, D3D::DestroyResource) before SetStreamSource; real D3DDevice_SetIndices inlines the +0x7A0 variant instead, so that prologue differs (the +0xF98 owner API is unidentified); stage/render-state tail via RwXbSet*State is untested; tried: D3DDevice_SetIndices(NULL,0))
// Unbinds the index buffer and both vertex streams and puts the RenderWare stage-0/1 texture
// states back to the plain (untextured) defaults (the d3d8ltcg.lib SetIndices release is inlined).
void ResetBlurDeviceState()
{
    D3DDevice_SetIndices(NULL, 0);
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

// FUNCTION: 0x00031ab0 (NONMATCHING structure, pass-mask arms, shader/constant calls and RS/stage inlines match; left: the game keeps the F vector at esp+0x10 / G at +0x30 (ours G +0x10, F +0x30), copies the mask with `mov cl,al` (ours re-reads [ebx+0x18]), hoists the 0.8f/0.25f constants into XMM3 and stores F before SetVertexShaderConstant1; tried: shader handles via g_graphicsManager vs gm, arm order, mask local (worse), local declaration orders, g at function scope, split 1/d*0.25*b)
// Draws one part of a blur set: binds its texture, picks the pixel shader and constants by the part's pass mask
// (gm and part on the stack, arg = the pass mask being drawn; ret 0xC).
void __stdcall DrawPart(CGraphicsManager *gmObj, SBlurPart *part, void *arg)
{
    char *gm = (char *)gmObj;
    CVec4 g;
    CTexture *tex = ((CTexture **)(gm + 0x334))[part->mode];
    if (tex)
        g_2dBoundTexture = tex;
    RwXbSetStageState(0, 0xB, 0);
    if (part->mask & 2) {
        RwXbSetRenderState(0x3B, part->f14);
        RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3E8));
    } else if (((unsigned char)part->mask & (unsigned char)(unsigned)arg) & 0xFC) {
        RwXbSetRenderState(0x3B, 0);
        RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3EC));
    } else {
        CVec4 e, f, h, v;
        CVec4 env = *(const CVec4 *)((char *)&g_environment + 0x60);
        e.x = env.x;
        e.y = env.y;
        e.z = env.z;
        float d, w;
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
            g.x = x;
            v = *(const CVec4 *)(gm + 0x360);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            signed char i = *(signed char *)(gm + 0x374);
            d = 1.0f - tune->a[i];
            float r = 1.0f / d;
            float q = r * 0.25f;
            w = q * tune->b[i];
        } else {
            g.x = 0.0f;
            g.y = 0.0f;
            g.z = 0.0f;
            g.w = part->f4;
            RwXbSetRenderState(0x3B, 1);
            BlurSlotSet(0, 0xB, 4);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3D8));
            D3DDevice_SetPixelShaderConstant(0xD, &g, 1);
            LightDraw(6, part->f10, part->off_c);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3DC));
            v = *(const CVec4 *)(gm + 0x350);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            d = 1.0f - tune->f68;
            float r = 1.0f / d;
            float q = r * 0.25f;
            w = q * tune->f6c;
            e.w = 0.8f;
        }
        f.x = 1.0f;
        f.y = 1.0f;
        f.z = d;
        f.w = w;
        D3DDevice_SetVertexShaderConstant1(0x6F, &v);
        D3DDevice_SetPixelShaderConstant(0xE, &e, 1);
        D3DDevice_SetPixelShaderConstant(0xF, &f, 1);
        h.x = 0.0f;
        h.y = 0.0f;
        h.z = 0.0f;
        h.w = g_blurConst;
        D3DDevice_SetPixelShaderConstant(3, &h, 1);
    }
    LightDraw(6, part->f10, part->off_c);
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

// FUNCTION: 0x000315c0 (NONMATCHING the 0x313E0 result matrix is read through EAX and rescaled into the same slot with &m rematerialised; here &m is kept in ESI and geo moves to EDI; tried: CMatrix-returning stand-in (slot pushed), pointer stand-in with m=*p / in-place p->row, row order)
// Sets up the blur geometry: the shader constant block at c0x60 is the source's matrix scaled by
// `scale`, and the object's two vertex buffers are bound to streams 0 and 1.
void __stdcall SetBlurGeometry(SBlurGeometry *geo, const SBlurGeometrySrc *src, float constant, float scale)
{
    g_blurConst = constant;
    CMatrix m;
    m = *BuildBlurMatrix(&m, (const char *)src + 0x5C);
    m.row[3] *= scale;
    m.row[2] *= scale;
    m.row[1] *= scale;
    m.row[0] *= scale;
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
