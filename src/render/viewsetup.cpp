// Set-up of the graphics manager's views (render targets, split screen, fonts, blur and glass overlay defaults) and the loading
// screen.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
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
#include "core/consts/distances.h"
#include <stddef.h>                     // wchar_t

// The file's own constants, in the game's order. SetBlurTimes has the numbers 15 to 80 in another order.
const float krBlurNearClip = 0.5f;
const float krBlurFarClip  = 10000.0f;
const float krBlurTime0    = 15.0f;
const float krBlurTime1    = 30.0f;
const float krBlurTime2    = 60.0f;
const float krBlurTime3    = 20.0f;
const float krBlurTime4    = 80.0f;
const float krBlurStart    = 0.0f;
extern const wchar_t kLoadingText[] = L"LOADING";                       // 0x00386720
const float krLoadingLeft  = 0.0f;                                      // nothing is known to read these two
const float krLoadingTop   = 0.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants59(float r)
{
    return r * krBlurNearClip * krHalfFrame + krBlurFarClip * krBlurTime0 - krBlurTime1 * r + krBlurTime2 * krBlurTime3 + krBlurTime4 * krBlurStart + krLoadingLeft - krLoadingTop;
}
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <xtl.h>
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/radialblur.h"
#include "render/bitmapfonts.h"           // g_fontGlobal, g_fontSmall, g_fontHead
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
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
char g_blurSlotTable[0x350];                             // 0x004D6C90
void HudBeginBatch();                                                           // 0x1C72F0
void HudEndBatch();                                                             // 0x1C6F30
void Set2DMode(int mode);                                                       // 0x1C82E0
void Flush2D();                                                                 // 0x1C69C0
extern unsigned int g_2dBatchCount;                                             // 0x004A1B9C
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);   // 0x1C75C0
static const int kScreenQuadModes[] = { 0, 1, 5, 2 };                         // 0x386738 (more entries follow)

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/raceobj.h"
#include "render/graphicsmgr.h"
#include "cg1/intersection.h"               // SphereInFrustum, CFrustumPlanes
bool ResetBlurSlotTable(void *table);

// FUNCTION: 0x0002ebe0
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
    AssignRef(view->f1c, 0.0f);         // ONLY-MATCHING: a plain store comes one instruction too late
    CTexDict *textures;
    view->f20 = 0.0f;
    view->f24 = 0.0f;
    view->f28 = 0.0f;
    view->b30 = 0;
    textures = g_hudTextures;
    view->mask = textures->Find("radialblurmask");
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    view->zero60 = zero;
    view->f70 = 0.5f;
    view->f74 = 0.5f;
    view->f78 = 0.9999f;
    view->f7c = 0.9999f;
    float *t = &view->f80;
    t[0] = 0.0f;
    t[1] = g_audioTime;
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

// Must stay the only caller of Create: only a function with a single caller aligns its own stack, as the game's Create does;
// with more callers all of them align it instead.
static inline void CreateTarget(CRenderTarget *target, int width, int height, int depth)
{
    target->Create(width, height, depth);
}

// FUNCTION: 0x0002ecc0
// Creates the manager's render targets (the full-size one at +0x310; the views at +0x90 and +0x130 are created
// empty) and gives the full-size one a 15 degree view window, then sets near 0.5 / far 10000 on all three.
// gm is the manager (+0x00 width, +0x04 height, +0x08 depth).
void __stdcall CreateEffectTargets(CGraphicsManager *gm)
{
    float halfWidthCopy;
    float halfWidthCopy2;
    CGraphicsManager *gmAlias = gm;
    CGraphicsManager *gmBase = gmAlias;
    gmBase = gmAlias = gmBase;
    CRenderTarget *mainTarget = (CRenderTarget *)(0x310 + ((char *)gmBase));
    CreateTarget(mainTarget, *(int *)(((char *)gmBase) + 0x00), *(int *)(((char *)gmBase) + 0x04), *(int *)(0x08 + ((char *)gmBase)));
    mainTarget->m_90 = 1.0f;
    CRenderTarget *viewA = (CRenderTarget *)(0x90 + ((char *)gmBase));
    RwV2d *viewWindowRecip = (RwV2d *)((char *)mainTarget + 0x50);
    {
        CreateTarget(viewA, 0, 0, 0);
    }
    viewA->m_90 = 1.0f;
    CRenderTarget *viewB = (CRenderTarget *)(0x130 + ((char *)gmBase));
    CreateTarget(viewB, 0, 0, 0);
    viewB->m_90 = 1.0f;
    float windowX = Tan(0.261799395f) * mainTarget->m_viewScale;
    {
        ((RwV2d *)((char *)mainTarget + 0x48))->x = windowX;
        {
            halfWidthCopy = windowX;
            float windowY = halfWidthCopy / mainTarget->m_aspect;
            {
                *(float *)(0x4C + ((char *)mainTarget)) = windowY;
            }
            halfWidthCopy2 = windowX;
            viewWindowRecip->x = 1.0f / halfWidthCopy2;
            viewWindowRecip->y = 1.0f / windowY;
        }
        RwCameraSetViewWindow(mainTarget->m_camera, (RwV2d *)(0x48 + (char *)mainTarget));
    }
    {
        *(float *)& mainTarget->m_6C = g_k3A7964;
        CRenderTarget *mainCopy = mainTarget;
        CRenderTarget *mainCopy2 = mainCopy;
        mainCopy2->SetNearClip(0.5f);
    }
    mainTarget->SetFarClip(g_k3A340C);
    viewA->SetNearClip(0.5f);
    viewA->SetFarClip(g_k3A340C);
    viewB->SetNearClip(0.5f);
    viewB->SetFarClip(g_k3A340C);
}

// FUNCTION: 0x0002ee70
// Frees the render targets, frames and cameras of the manager's three views (slots at +0xE8,
// +0x188 and +0x368; each holds camera, frame and two rasters) and clears the pointers.
void CGraphicsManager::FreeViewTargets()
{
    char *base = (char *)this;
    FreeViewSlot(base + 0xE8);
    FreeViewSlot(base + 0x188);
    FreeViewSlot(base + 0x368);
}

extern const char *g_globalFontName;                                            // 0x003C84C8 "GlobalFont"
extern const char *g_headFontName;                                              // 0x003C84CC "HeadFont"
extern DWORD g_debugVertexShader;                                               // 0x00460764
extern const DWORD g_blurVSDecl[];                                              // 0x00387CD4
extern DWORD g_blurVSProgram[];                                                 // 0x003EAD60 (graphicsmgr.cpp)
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
struct SBlurTune                                                                // 0x004D6FE0
{
    float f00, f04, f08, f0c, f10, f14, f18, f1c;
    char pad20[5];
    unsigned char b25;
    SBlurTune() {}                      // must stay: it decides where the object lies in memory
};
SBlurTune g_blurTune;                                   // 0x004D6FE0
#define g_modelBlurResetState IN_OBJECT(g_blurSlotTable, 0, int (*)[6])  // 0x004D6C90
void Init2DState();                                                             // 0x1C7150
void FontEqualiseDigits(CFont *font);                                           // 0x1C1480

struct SVec2f { float x, y; };
// The manager's blur-effect fields as InitBlurEffects 0x2EF90 sees them.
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
    char     pad48;
    unsigned char b49;                      // +0x49
    char     pad4a[0x68 - 0x4A];
    float    t68[5];                        // +0x68 15 30 60 20 80
};

static __forceinline void SetBlurTimes(SBlurEffectsView *v)
{
    v->t68[0] = 15.0f;
    v->t68[1] = g_k3A7964;
    v->t68[2] = 60.0f;
    v->t68[3] = g_k3A7950;                  // 20. Must be the named constant, not a literal
    v->t68[4] = 80.0f;
}

// The scale part of InitBlurView's defaults (+0x90, +0x94, +0x98).
static __forceinline void ResetBlurScale(SBlurView *view)
{
    view->f90 = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
}

// Loads one font of the font table: its texture comes from the slot's dictionary; a font file
// that is still a file image gets its glyph table relocated (inlined) before the digits are equalised.
static __forceinline void LoadBlurFont(CFont **slot, CTexDict *dict, const char *name)     // name: must be passed by value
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

// FUNCTION: 0x0002ef90
// Sets up the manager's blur effects: the debug vertex shader, the effect render targets, the view
// defaults, the global blur tuning values and the three bitmap fonts, then selects view 0.
// ONLY-MATCHING: which pointer a store goes through (v, gm, self, a view of its own) decides the order of the stores. The fonts
// must stay three separate objects whose address nobody takes (render/bitmapfonts.h).
void __stdcall InitBlurEffects(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    CGraphicsManager *gm_0 = gm;
    char *self = (char *) gm_0;
    SBlurEffectsView *v = (SBlurEffectsView *) gm_0;
    Init2DState();
    D3DDevice_CreateVertexShader(g_blurVSDecl, g_blurVSProgram, &g_debugVertexShader, 0);
    g_blurEffectsOn = true;
    CreateEffectTargets(gm_0);
    v->i38[0] = 0;
    v->i38[1] = 0;
    v->i38[2] = 0;
    v->i38[3] = 0;
    {
        SVec2f &origin = ((SBlurEffectsView *)gm)->v1c;     // through gm, not v (see above)
        origin.x = 0.0f;
        origin.y = 0.0f;
    }
    v->v28 = v->v1c;
    *(int *)(self + 0x3B0) = 0;
    *(int *)(self + 0x3B4) = 0;
    v->b0c = 0;
    v->b0f = 0;
    v->v30 = v->v28;
    // must be set group by group, the second group first
    g_blurTune.f10 = 0.18357098f;
    g_blurTune.f14 = 0.816429f;
    g_blurTune.f18 = 1.0f;
    g_blurTune.f1c = 1.0f;
    g_blurTune.f00 = 0.039943766f;
    g_blurTune.f04 = 0.96005625f;
    g_blurTune.f08 = 1.0f;
    g_blurTune.f0c = 1.0f;
    g_blurTune.b25 = 0;
    {
        int i = 0;
        while (i < 6) {
            g_modelBlurResetState[i] = -1;
            i++;
        }
    }
    SetBlurTimes(v);
    // the two blur views (as in InitGlassOverlay)
    ResetBlurScale((SBlurView *)(self + 0x1D0));
    ResetBlurScale((SBlurView *)(self + 0x270));
    CFont **fonts = v->fonts;               // must stay a pointer of its own
    fonts[0] = g_fontGlobal.font;
    ((SBlurEffectsView *)gm)->b49 = 0;      // through gm, not v (see above)
    fonts[1] = g_fontHead.font;
    fonts[2] = g_fontSmall.font;
    LoadBlurFont(&v->fonts[0], g_fontGlobal.dict, g_globalFontName);
    LoadBlurFont(&v->fonts[1], g_fontHead.dict, g_headFontName);
    LoadBlurFont(&v->fonts[2], g_fontSmall.dict, "SmallFont");
    SetBlurTimes(v);
    gm_0->SetView(0);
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

// Fields of one of the manager's view slots (0xA0 bytes each, starting at +0x90), named for slot 0 and reached through
// `this + n*0xA0`.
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
// The same fields from the slot's own start.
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

// FUNCTION: 0x0002f380
// Sets up view `view`'s sub-rasters (the full back buffer, plus the second one if present) and
// records its size, aspect ratios and depth value; remembers whether it is a split (non-zero) view.
void CGraphicsManager::SetView(int view)
{
    RwRect rect;
    rect.x = 0;
    rect.y = 0;
    char *self = (char *) this;
    rect.w = *(int *)(self + 0x00);
    float aspect, ratio;
    rect.h = *(int *)(self + 0x04);
    if (self[0x0D]) {
        ratio = 16.0f / 9.0f;
        aspect = 1.2f;
    } else {
        ratio = 4.0f / 3.0f;
        aspect = 1.0f;
    }
    RwRasterSubRaster(((SGmView *)(SGmView *)(self + view * 0xA0))->raster0, *(RwRaster * *)(self + 0x370), &rect);
    RwRaster *second = *(RwRaster * *)(0x374 + self);
    if (second != 0) {
        RwRasterSubRaster(((SGmView *)(SGmView *)(self + view * 0xA0))->raster1, second, &rect);
    }
    int *wh = &((SGmView *)(self + view * 0xA0))->width;   // ONLY-MATCHING: width, height and depth through one pointer
    wh[0] = rect.w;
    wh[1] = rect.h;
    wh[2] = *(int *)(self + 0x390);                         // depth (+0x110)
    ((SGmView *)(self + view * 0xA0))->ratio = ratio;     // must be stored before aspect
    ((SGmView *)(self + view * 0xA0))->aspect = aspect;
    *(int *)(self + 0x50) = (view != 0);    // must be stored last
}

// FUNCTION: 0x0002f480 ?SetSplitViews@CGraphicsManager@@QAEXXZ
// Sets up the two split-screen views (slots 0 and 1): the screen is halved (top/bottom when the
// split flag at +0x0F is clear, left/right otherwise), both views take the same sub-rasters of the
// back buffer and the aspect/ratio pair of the half-screen shape (4:3 or 16:9 source).
void CGraphicsManager::SetSplitViews()
{
    char *self = (char *)this;
    RwRect rects[2];
    RwRect &first = rects[0];
    RwRect &second = rects[1];
    first.y = 0;
    first.x = 0;
    float ratio, aspect;
    if (!self[0x0F]) {
        int w = *(int *)(self + 0x00);
        int h = *(int *)(self + 0x04);
        int half = h / 2;
        first.w = w;
        first.h = half;
        second.y = half;
        second.w = w;
        second.x = 0;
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
        int half = w / 2;
        int h = *(int *)(self + 0x04);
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
    SGmViewSlot *v1 = (SGmViewSlot *)(self + 0x90);
    RwRasterSubRaster(v1->raster0, *(RwRaster **)(self + 0x370), &first);
    RwRaster *back = *(RwRaster **)(self + 0x374);
    if (back)
        RwRasterSubRaster(v1->raster1, back, &first);
    v1->width = first.w;
    v1->height = first.h;
    int *d1 = &v1->depth;               // ONLY-MATCHING: the depth through a pointer (d2 too)
    *d1 = *(int *)(self + 0x390);
    v1->ratio = ratio;
    v1->aspect = aspect;
    SGmViewSlot *v2 = (SGmViewSlot *)(self + 0x90) + 1;
    RwRasterSubRaster(v2->raster0, *(RwRaster **)(self + 0x370), &second);
    back = *(RwRaster **)(self + 0x374);
    if (back)
        RwRasterSubRaster(v2->raster1, back, &second);
    v2->width = second.w;
    v2->height = second.h;
    int *d2 = &v2->depth;
    *d2 = *(int *)(self + 0x390);
    v2->ratio = ratio;
    v2->aspect = aspect;
    *(int *)(self + 0x50) = 2;
}

#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours); // 0x001C7EC0
void Flush2D();                         // 0x001C69C0

static float s_loadingProgress;         // 0x0075479C (bar fill, 0..1 of the 160-unit bar)
static float s_loadingRuleY[2] = { 205.0f, 260.0f };   // 0x003C84D0 (y of the two gradient rules)

// One 2-unit gradient rule of the loading screen, from x0 to x1 at layout height y (scaled to the screen).
static __forceinline void DrawLoadingRule(CVec2 *q, CVec2 *origin, const CVec4 *cols, const CVec2 &scale,
                                          float x0, float x1, float y)
{
    q[0].x = x0;
    q[0].y = y;
    q[1].x = x0;
    q[1].y = y + 2.0f;
    q[2].x = x1;
    q[2].y = y;
    q[3].x = x1;
    q[3].y = y + 2.0f;
    for (int i = 0; i < 4; i++) {
        q[i].x = scale.x * q[i].x;
        q[i].y = scale.y * q[i].y;
    }
    origin->Set(0.0f, 0.0f);
    DrawFeColouredQuad(origin, q, 4, cols);
}

// FUNCTION: 0x0002f650 ?RenderLoadingFrame@@YGXM@Z
// Draws one frame of the loading screen: "LOADING", a bar and two rules. A progress above 0 sets the bar (0..1); otherwise the
// bar creeps on by a hundredth per frame until it is three quarters full. (The guard bits of the statics are at 0x754C30.)
void __stdcall RenderLoadingFrame(float progress)
{
    CVec4 tint;
    tint.x = 1.0f;
    tint.y = 1.0f;
    tint.z = 1.0f;
    tint.w = 1.0f;
    CVec2 origin(0.0f, 0.0f);
    static CVec2 s_scale(1.0f, 0.9f);
    static CVec2 s_titlePos(320.0f, 160.0f);
    static CVec2 s_textPos(320.0f, 210.0f);
    static CVec2 s_linePos0(320.0f, 260.0f);
    static CVec2 s_linePos1(320.0f, 310.0f);
    const float kBarW = 160.0f;
    static float s_barX = 320.0f - kBarW * 0.5f;
    CVec2 q[4];
    CVec4 cols[4];
    CVec4 light, dark;
    float px;
    int i;
    // ONLY-MATCHING: not used. They must be named before s_scale.y for the order of the factors in DrawLoadingRule.
    float ruleY0 = s_loadingRuleY[0], ruleY1 = s_loadingRuleY[1];

    if (progress > 0.0f)
        s_loadingProgress = progress;
    if (g_game.b2CE62 && !g_netConnecting)
        g_game.input.Poll();
    D3DDevice_Clear(0, 0, 0xF3, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    g_graphicsManager.RenderWater(0);
    HudBeginBatch();

    // "LOADING", centred at the top of the bar.
    dark.x = 0.36f;
    dark.y = 0.6f;
    dark.z = 0.75f;
    dark.w = 1.0f;
    dark *= tint;
    float size = s_scale.y * 40.0f;
    DrawFontString(g_graphicsManager.m_font, kLoadingText,
                   (320.0f - HudFontTextWidth(g_graphicsManager.m_font, (const unsigned short *)kLoadingText) * size * 0.5f) * s_scale.x,
                   s_textPos.y * s_scale.y, size, &dark.x);

    // The bar's frame, and its black inside one pixel in.
    light.x = 0.62f;
    light.y = 0.769f;
    light.z = 0.969f;
    light.w = 1.0f;
    light *= tint;
    q[0].x = s_barX;
    q[0].y = 420.0f;
    q[1].x = s_barX + kBarW;
    q[1].y = 435.0f;
    for (i = 0; i < 2; i++) {
        q[i].x = s_scale.x * q[i].x;
        q[i].y = s_scale.y * q[i].y;
    }
    Draw2DFlatRects(&light, &origin, q, 1);

    light.x = 0.0f;
    light.y = 0.0f;
    light.z = 0.0f;
    light.w = 1.0f;
    q[0].x = s_barX + 1.0f / s_scale.x;
    q[0].y = 1.0f / s_scale.y + 420.0f;
    q[1].x = s_barX + kBarW - 1.0f / s_scale.x;
    q[1].y = 435.0f - 1.0f / s_scale.y;
    for (i = 0; i < 2; i++) {
        q[i].x = s_scale.x * q[i].x;
        q[i].y = s_scale.y * q[i].y;
    }
    Draw2DFlatRects(&light, &origin, q, 1);

    // The fill, two pixels in, as two vertical gradients meeting at 423.75.
    light.x = 0.36f;
    light.y = 0.6f;
    light.z = 0.75f;
    light.w = 1.0f;
    light *= tint;
    dark.x = 0.0f;
    dark.y = 0.0f;
    dark.z = 0.1f;
    dark.w = 1.0f;
    dark *= tint;

    cols[0] = dark;
    cols[1] = light;
    cols[2] = dark;
    cols[3] = light;
    px = 1.0f / s_scale.x;
    q[0].x = px * 2.0f + s_barX;
    q[0].y = 2.0f / s_scale.y + 420.0f;
    q[1].x = px * 2.0f + s_barX;
    q[1].y = 423.75f;
    q[2].x = (kBarW - px * 4.0f) * s_loadingProgress + px * 2.0f + s_barX;
    q[2].y = 2.0f / s_scale.y + 420.0f;
    q[3].x = (kBarW - px * 4.0f) * s_loadingProgress + px * 2.0f + s_barX;
    q[3].y = 423.75f;
    for (i = 0; i < 4; i++) {
        q[i].x = s_scale.x * q[i].x;
        q[i].y = s_scale.y * q[i].y;
    }
    origin.Set(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);

    cols[0] = light;
    cols[1] = dark;
    cols[2] = light;
    cols[3] = dark;
    px = 1.0f / s_scale.x;
    q[0].x = px * 2.0f + s_barX;
    q[0].y = 423.75f;
    q[1].x = px * 2.0f + s_barX;
    q[1].y = 435.0f - 2.0f / s_scale.y;
    q[2].x = (kBarW - px * 4.0f) * s_loadingProgress + px * 2.0f + s_barX;
    q[2].y = 423.75f;
    q[3].x = (kBarW - px * 4.0f) * s_loadingProgress + px * 2.0f + s_barX;
    q[3].y = 435.0f - 2.0f / s_scale.y;
    for (i = 0; i < 4; i++) {
        q[i].x = s_scale.x * q[i].x;
        q[i].y = s_scale.y * q[i].y;
    }
    origin.Set(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);

    // The two rules, each fading out from the middle of the screen.
    cols[0] = dark;
    cols[1] = dark;
    cols[2] = light;
    cols[3] = light;
    DrawLoadingRule(q, &origin, cols, s_scale, 0.0f, 320.0f, s_loadingRuleY[0]);
    DrawLoadingRule(q, &origin, cols, s_scale, 0.0f, 320.0f, s_loadingRuleY[1]);
    cols[0] = light;
    cols[1] = light;
    cols[2] = dark;
    cols[3] = dark;
    DrawLoadingRule(q, &origin, cols, s_scale, 320.0f, 640.0f, s_loadingRuleY[0]);
    DrawLoadingRule(q, &origin, cols, s_scale, 320.0f, 640.0f, s_loadingRuleY[1]);

    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    RwCameraEndUpdate(*(RwCamera **)((char *)g_graphicsManager.m_currentView + 0x58));
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
    if (s_loadingProgress < 0.75f)
        s_loadingProgress += 0.01f;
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
    Draw2DFlatRects(&tint, rect, rect, 1);
    Set2DMode(0);
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
}
extern const DWORD g_blurVSDecl[7];
extern const char *g_globalFontName;
extern const char *g_headFontName;
extern DWORD g_debugVertexShader;
extern bool g_blurEffectsOn;
extern CGraphicsManager g_graphicsManager;
