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

// The file's own constants, in the game's order. krLodDistance0 to 4 are the distances of the levels of
// detail, in the order in which SetLodDistances stores them.
const float krViewNearClip = 0.5f;
const float krViewFarClip  = 10000.0f;
const float krLodDistance0    = 15.0f;
const float krLodDistance1    = 30.0f;
const float krLodDistance2    = 60.0f;
const float krLodDistance3    = 20.0f;
const float krLodDistance4    = 80.0f;
const float krBlurStart    = 0.0f;
extern const wchar_t kLoadingText[] = L"LOADING";                       // 0x00386720
const float krLoadingLeft  = 0.0f;                                      // nothing is known to read these two
const float krLoadingTop   = 0.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants59(float r)
{
    return r * krViewNearClip * krHalfFrame + krViewFarClip * krLodDistance0 - krLodDistance1 * r + krLodDistance2 * krLodDistance3 + krLodDistance4 * krBlurStart + krLoadingLeft - krLoadingTop;
}
#include "core/inobject.h"
#include "core/rdataconst.h"
#include <xtl.h>
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/carmeshdraw.h"
#include "render/bitmapfonts.h"           // g_fontGlobal, g_fontSmall, g_fontHead
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "track/texdict.h"
#include "rw/rwcore.h"
#include "cg1/font.h"
#include "cg1/packedtexture.h"
#include "audio/enginesoundcfg.h"
#include "cg1/rendertarget.h"
#include "audio/soundmgr.h"          // g_audioTime
#include <xgmath.h>
#include <xmmintrin.h>
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
char g_modelDrawState[0x350];                             // 0x004D6C90
void Begin2D();                                                           // 0x1C72F0
void End2D();                                                             // 0x1C6F30
void Set2DMode(int mode);                                                       // 0x1C82E0
void Flush2D();                                                                 // 0x1C69C0
extern unsigned int g_2dBatchCount;                                             // 0x004A1B9C
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);   // 0x1C75C0
static const int kScreenQuadModes[] = { 0, 1, 5, 2 };                         // 0x386738 DrawScreenQuad's `mode` -> Set2DMode's

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"
#include "cg1/intersection.h"               // SphereInFrustum, CFrustumPlanes
bool ResetModelDrawState(SModelDrawState *state);

// FUNCTION: 0x0002ebe0
// Resets a blur view to its defaults and looks up its mask texture.
bool InitBlurView(SBlurView *view)
{
    view->centreX = 0.5f;
    view->centreY = 0.5f;
    view->sizeW = 0.5f;
    view->sizeH = 0.5f;
    view->tapX = 0.99f;
    view->tapY = 0.99f;
    view->f18 = 1.0f;
    AssignRef(view->strength, 0.0f);    // ONLY-MATCHING: a plain store comes one instruction too late
    CTexDict *textures;
    view->dir.x = 0.0f;
    view->dir.y = 0.0f;
    view->dir.z = 0.0f;
    view->oneQuad = false;
    textures = g_hudTextures;
    view->mask = textures->Find("radialblurmask");
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    view->blur.pos = zero;
    view->blur.centre.x = 0.5f;
    view->blur.centre.y = 0.5f;
    view->blur.scaleX = 0.9999f;
    view->blur.scaleY = 0.9999f;
    float *t = &view->blur.strength;    // and blur.time behind it
    t[0] = 0.0f;
    t[1] = g_audioTime;
    view->fogEnd = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
    return true;
}

static __forceinline void FreeViewSlot(SRenderView *v)
{
    RwRasterDestroy(v->raster);
    RwRasterDestroy(v->zRaster);
    RwFrameDestroy(v->frame);
    _rwObjectHasFrameSetFrame(v->camera, NULL);
    RwCameraDestroy(v->camera);
    v->raster = 0;
    v->zRaster = 0;
    v->camera = 0;
    v->frame = 0;
    v->target = 0;
}

// Must stay the only caller of Create: only a function with a single caller aligns its own stack, as the game's Create does;
// with more callers all of them align it instead.
static inline void CreateTarget(CRenderTarget *target, int width, int height, int depth)
{
    target->Create(width, height, depth);
}

// FUNCTION: 0x0002ecc0
// Creates the manager's render targets (the full-size one; the two half views are created empty) and gives the full-size one
// a view 30 degrees wide, then sets near 0.5 / far 10000 on all three.
void __stdcall CreateViewTargets(CGraphicsManager *gm)
{
    float halfWidthCopy;
    float halfWidthCopy2;
    CGraphicsManager *gmAlias = gm;
    CGraphicsManager *gmBase = gmAlias;
    gmBase = gmAlias = gmBase;
    CRenderTarget *mainTarget = (CRenderTarget *)&gmBase->m_fullView;
    CreateTarget(mainTarget, gmBase->m_width, gmBase->m_height, gmBase->m_bitsPerPixel);
    mainTarget->m_lodScale = 1.0f;
    CRenderTarget *viewA = (CRenderTarget *)&gmBase->m_halfViews[0];
    RwV2d *viewWindowRecip = (RwV2d *)&((SRenderView *)mainTarget)->invWindowX;
    {
        CreateTarget(viewA, 0, 0, 0);
    }
    viewA->m_lodScale = 1.0f;
    CRenderTarget *viewB = (CRenderTarget *)&gmBase->m_halfViews[1];
    CreateTarget(viewB, 0, 0, 0);
    viewB->m_lodScale = 1.0f;
    float windowX = Tan(0.261799395f) * mainTarget->m_viewScale;
    {
        ((SRenderView *)mainTarget)->windowX = windowX;
        {
            halfWidthCopy = windowX;
            float windowY = halfWidthCopy / mainTarget->m_aspect;
            {
                ((SRenderView *)mainTarget)->windowY = windowY;
            }
            halfWidthCopy2 = windowX;
            viewWindowRecip->x = 1.0f / halfWidthCopy2;
            viewWindowRecip->y = 1.0f / windowY;
        }
        RwCameraSetViewWindow(mainTarget->m_camera, (RwV2d *)&((SRenderView *)mainTarget)->windowX);
    }
    {
        ((SRenderView *)mainTarget)->fov = kThirty;
        CRenderTarget *mainCopy = mainTarget;
        CRenderTarget *mainCopy2 = mainCopy;
        mainCopy2->SetNearClip(0.5f);
    }
    mainTarget->SetFarClip(k10000);
    viewA->SetNearClip(0.5f);
    viewA->SetFarClip(k10000);
    viewB->SetNearClip(0.5f);
    viewB->SetFarClip(k10000);
}

// FUNCTION: 0x0002ee70
// Frees the render targets, frames and cameras of the manager's three views and clears the pointers.
void CGraphicsManager::FreeViewTargets()
{
    FreeViewSlot(&m_halfViews[0]);
    FreeViewSlot(&m_halfViews[1]);
    FreeViewSlot(&m_fullView);
}

const char *g_globalFontName = "GlobalFont";                                    // 0x003C84C8
const char *g_headFontName = "HeadFont";                                        // 0x003C84CC
extern DWORD g_debugVertexShader;                                               // 0x00460764
extern const DWORD g_debugVSDecl[];                                              // 0x00387CD4
extern DWORD g_debugVSProgram[];                                                 // 0x003EAD60 (graphicsmgr.cpp)
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
SReflectionConsts g_reflectionTune;                                  // 0x004D6FE0
#define g_modelDrawResetState IN_OBJECT(g_modelDrawState, 0, int (*)[6])  // 0x004D6C90
void Init2DState();                                                             // 0x1C7150
void FontEqualiseDigits(CFont *font);                                           // 0x1C1480

// A pair of screen offsets, copied together.
struct SVec2f { float x, y; };

static __forceinline void SetLodDistances(CGraphicsManager *v)
{
    v->m_carLodDistances[0] = 15.0f;
    v->m_carLodDistances[1] = kThirty;
    v->m_carLodDistances[2] = 60.0f;
    v->m_trafficLodNear = kTwenty;           // 20. Must be the named constant, not a literal
    v->m_trafficLodFar = 80.0f;
}

// The last part of InitBlurView's defaults (+0x90, +0x94, +0x98).
static __forceinline void ResetBlurScale(SBlurView *view)
{
    view->fogEnd = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
}

// Loads one font of the font table: its texture comes from the slot's dictionary; a font file
// that is still a file image gets its glyph table relocated (inlined) before the digits are equalised.
static __forceinline void LoadBlurFont(CFont **slot, CTexDict *dict, const char *name)     // name: must be passed by value
{
    CTexture *tex = dict->Find(name);
    CFont *f = *slot;
    f->texture = tex;
    if (f->relocated == 0) {
        *(int *)&f->last += (int)f;
        int *glyphs = (int *)f->buckets;
        for (int i = 0x80; i != 0; i--, glyphs++)
            *glyphs += (int)f;
        f->relocated = 1;
    }
    FontEqualiseDigits(*slot);
}

// FUNCTION: 0x0002ef90
// The manager's part of the start-up: 2D drawing, the debug vertex shader, the
// render targets of the views, the constants of the cars' reflections, the distances of the levels of detail and the three
// bitmap fonts, then one view over the whole screen.
// ONLY-MATCHING: which pointer a store goes through (v, gm, self, a view of its own) decides the order of the stores. The fonts
// must stay three separate objects whose address nobody takes (render/bitmapfonts.h).
void __stdcall InitViewsAndFonts(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    CGraphicsManager *gm_0 = gm;
    char *self = (char *) gm_0;
    CGraphicsManager *v = gm_0;
    Init2DState();
    D3DDevice_CreateVertexShader(g_debugVSDecl, g_debugVSProgram, &g_debugVertexShader, 0);
    g_blurEffectsOn = true;
    CreateViewTargets(gm_0);
    v->m_glassTextures[0] = 0;
    v->m_glassTextures[1] = 0;
    v->m_glassTextures[2] = 0;
    v->m_undersideTexture = 0;
    {
        SVec2f &origin = *(SVec2f *)&gm->m_screenAccumX;     // through gm, not v (see above)
        origin.x = 0.0f;
        origin.y = 0.0f;
    }
    *(SVec2f *)&v->m_screenOffset = *(SVec2f *)&v->m_screenAccumX;
    ((CGraphicsManager *)self)->m_currentView = 0;
    ((CGraphicsManager *)self)->m_currentBlurView = 0;
    v->m_mirrored = 0;
    v->m_splitSideBySide = 0;
    *(SVec2f *)&v->m_screenLast = *(SVec2f *)&v->m_screenOffset;
    // must be set group by group, the second group first
    g_reflectionTune.f10 = 0.18357098f;
    g_reflectionTune.f14 = 0.816429f;
    g_reflectionTune.f18 = 1.0f;
    g_reflectionTune.f1c = 1.0f;
    g_reflectionTune.f00 = 0.039943766f;
    g_reflectionTune.f04 = 0.96005625f;
    g_reflectionTune.f08 = 1.0f;
    g_reflectionTune.f0c = 1.0f;
    g_reflectionTune.cullCCW = 0;
    {
        int i = 0;
        while (i < 6) {
            g_modelDrawResetState[i] = -1;
            i++;
        }
    }
    SetLodDistances(v);
    // the two blur views (as in InitCarTexturesAndSwitches)
    ResetBlurScale((SBlurView *)((CGraphicsManager *)self)->m_blurViews[0]);
    ResetBlurScale((SBlurView *)((CGraphicsManager *)self)->m_blurViews[1]);
    CFont **fonts = &v->m_font;             // must stay a pointer of its own
    fonts[0] = g_fontGlobal.font;
    gm->m_pad49 = 0;                        // through gm, not v (see above)
    fonts[1] = g_fontHead.font;
    fonts[2] = g_fontSmall.font;
    LoadBlurFont(&v->m_font, g_fontGlobal.dict, g_globalFontName);
    LoadBlurFont(&v->m_fontTitle, g_fontHead.dict, g_headFontName);
    LoadBlurFont(&v->m_fontSmall, g_fontSmall.dict, "SmallFont");
    SetLodDistances(v);
    gm_0->SetView(0);
    ((CGraphicsManager *)self)->m_fullView.fov = -1.0f;
    ((CGraphicsManager *)self)->m_halfViews[0].fov = -1.0f;
    ((CGraphicsManager *)self)->m_halfViews[1].fov = -1.0f;
    ((CGraphicsManager *)self)->m_setupStage = 1;
}

// FUNCTION: 0x0002f260
// The second part of the start-up, once the textures are loaded: looks up the textures that all cars share (their glass whole,
// cracked and smashed, and the underside), sets the screen effects of the two views and the state of the car drawing to their
// defaults, and turns every part of the picture on.
bool __stdcall InitCarTexturesAndSwitches(CGraphicsManager *gm)
{
    gm->m_7c = 0;
    gm->m_glassTextures[0] = g_hudTextures->Find("UnbrokenGlass");
    gm->m_glassTextures[1] = g_hudTextures->Find("CrackedGlass");
    gm->m_glassTextures[2] = g_hudTextures->Find("SmashedGlass");
    gm->m_undersideTexture = g_hudTextures->Find("VehicleUnderside");
    InitBlurView((SBlurView *)gm->m_blurViews[0]);
    InitBlurView((SBlurView *)gm->m_blurViews[1]);
    ResetModelDrawState((SModelDrawState *)g_modelDrawState);
    gm->m_48 = 0;
    gm->m_4c = 0;
    gm->m_5c = 0;
    gm->m_drawWorld = 1;
    gm->m_drawBlurredWorld = 1;
    gm->m_trackMeshesOn = 1;
    gm->m_cubeTrackMeshesOn = 1;
    gm->m_sceneryOn = 1;
    gm->m_meshInstancesOn = 1;
    gm->m_crashPropsOn = 1;
    gm->m_trafficDrawOn = 1;
    gm->m_carsDrawOn = 1;
    gm->m_blobShadowsOn = 1;
    gm->m_60 = 1;
    gm->m_61 = 1;
    gm->m_screenBlurOn = true;
    gm->m_hudOn = 1;
    gm->m_coronaPassOn = 1;
    gm->m_viewHasWorld = true;
    gm->m_setupStage = 0x17;
    return true;
}

// FUNCTION: 0x0002f330
// Picks the camera and the screen effects for `view` (0 = the whole screen for HUD and menus, 1 and 2 = the view of the first
// and the second player; any other value keeps the current pair), then starts updating its RenderWare camera.
void CGraphicsManager::BeginView(int view)
{
    SRenderView *camera;
    char *blur;
    switch (view) {
    case VIEW_SCREEN:
        camera = &m_fullView;
        blur = m_blurViews[0];
        break;
    case VIEW_PLAYER1:
        camera = &m_halfViews[0];
        blur = m_blurViews[0];
        break;
    case VIEW_PLAYER2:
        camera = &m_halfViews[1];
        blur = m_blurViews[1];
        break;
    default:
        goto begin;
    }
    m_currentView = (CViewCamera *)camera;
    m_currentBlurView = blur;
begin:
    RwCameraBeginUpdate(((SRenderView *)m_currentView)->camera);
}

// FUNCTION: 0x0002f380
// Gives the view of player `view` (0 or 1) the whole screen: sub-rasters of the back buffer and the depth buffer, size, aspect
// ratio and depth. m_splitMode then says whose view it is (0 or 1; SetSplitViews sets 2 for both).
void CGraphicsManager::SetView(int view)
{
    RwRect rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = m_width;
    float windowScale, aspect;
    rect.h = m_height;
    if (m_widescreen) {
        aspect = 16.0f / 9.0f;
        windowScale = 1.2f;
    } else {
        aspect = 4.0f / 3.0f;
        windowScale = 1.0f;
    }
    RwRasterSubRaster(m_halfViews[view].raster, m_fullView.raster, &rect);
    RwRaster *zRaster = m_fullView.zRaster;
    if (zRaster != 0) {
        RwRasterSubRaster(m_halfViews[view].zRaster, zRaster, &rect);
    }
    int *wh = &m_halfViews[view].width;     // ONLY-MATCHING: width, height and depth through one pointer
    wh[0] = rect.w;
    wh[1] = rect.h;
    wh[2] = m_fullView.depth;
    m_halfViews[view].aspect = aspect;      // must be stored before windowScale
    m_halfViews[view].windowScale = windowScale;
    m_splitMode = (view != 0);              // must be stored last
}

// FUNCTION: 0x0002f480 ?SetSplitViews@CGraphicsManager@@QAEXXZ
// Sets up the two split-screen views (slots 0 and 1): the screen is halved (top/bottom when the
// split flag at +0x0F is clear, left/right otherwise), both views take the same sub-rasters of the
// back buffer and the aspect/ratio pair of the half-screen shape (4:3 or 16:9 source).
void CGraphicsManager::SetSplitViews()
{
    RwRect rects[2];
    RwRect &first = rects[0];
    RwRect &second = rects[1];
    first.y = 0;
    first.x = 0;
    float aspect, windowScale;
    if (!m_splitSideBySide) {
        int w = m_width;
        int h = m_height;
        int half = h / 2;
        first.w = w;
        first.h = half;
        second.y = half;
        second.w = w;
        second.x = 0;
        second.h = h - half;
        if (m_widescreen) {
            aspect = 3.5555556f;
            windowScale = 1.62f;
        } else {
            aspect = 2.6666667f;
            windowScale = 1.35f;
        }
    } else {
        int w = m_width;
        int half = w / 2;
        int h = m_height;
        first.w = half;
        first.h = h;
        second.x = half;
        second.y = 0;
        second.w = w - half;
        second.h = h;
        if (m_widescreen) {
            aspect = 0.8888889f;
            windowScale = 0.75f;
        } else {
            aspect = 0.6666667f;
            windowScale = 0.55f;
        }
    }
    // Player 1's half of the screen, then player 2's.
    SRenderView *half1 = &m_halfViews[0];
    RwRasterSubRaster(half1->raster, m_fullView.raster, &first);
    RwRaster *zRaster = m_fullView.zRaster;
    if (zRaster)
        RwRasterSubRaster(half1->zRaster, zRaster, &first);
    half1->width = first.w;
    half1->height = first.h;
    int *depth1 = &half1->depth;        // ONLY-MATCHING: the depth through a pointer (depth2 too)
    *depth1 = m_fullView.depth;
    half1->aspect = aspect;
    half1->windowScale = windowScale;
    SRenderView *half2 = m_halfViews + 1;
    RwRasterSubRaster(half2->raster, m_fullView.raster, &second);
    zRaster = m_fullView.zRaster;
    if (zRaster)
        RwRasterSubRaster(half2->zRaster, zRaster, &second);
    half2->width = second.w;
    half2->height = second.h;
    int *depth2 = &half2->depth;
    *depth2 = m_fullView.depth;
    half2->aspect = aspect;
    half2->windowScale = windowScale;
    m_splitMode = 2;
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
    if (g_game.pollWhileLoading && !g_netConnecting)
        g_game.input.Poll();
    D3DDevice_Clear(0, 0, 0xF3, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    g_graphicsManager.StartView(0);
    Begin2D();

    // "LOADING", centred between the two rules.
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
    End2D();
    RwCameraEndUpdate(((SRenderView *)g_graphicsManager.m_currentView)->camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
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
    const SRenderView *view = (const SRenderView *)m_currentView;
    CVec2 rect[2];
    rect[0].x = 0.0f;
    rect[0].y = 0.0f;
    rect[1].x = (float)view->width;
    rect[1].y = (float)view->height;
    Begin2D();
    Set2DMode(kScreenQuadModes[mode]);
    CVec4 tint = *colour * scale;
    Draw2DFlatRects(&tint, rect, rect, 1);
    Set2DMode(0);
    if (g_2dBatchCount > 0)
        Flush2D();
    End2D();
}
extern const DWORD g_debugVSDecl[7];
extern DWORD g_debugVertexShader;
extern bool g_blurEffectsOn;
extern CGraphicsManager g_graphicsManager;

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// The three built-in bitmap fonts (render/bitmapfonts.h). They are artwork and not in the repository: the build of the Xbox file compiles
// them from the user's own copy of the game (tools/fontart.py writes the header, tools/ltcgfull.py defines B3_FONT_ART), everybody
// else reads them from the disc image.
#ifdef B3_FONT_ART
#include "render/fontart.h"
#else
extern unsigned char g_globalFontData[];                 // 0x003C84D8
extern unsigned char g_fontTexDictGlobal[];              // 0x003C9BB8
extern unsigned char g_headFontData[];                   // 0x003D9CB8
extern unsigned char g_fontTexDict2[];                   // 0x003DA2B8
extern unsigned char g_smallFontData[];                  // 0x003E23B8
extern unsigned char g_fontTexDict1[];                   // 0x003E3A98
#endif
SBitmapFont g_fontGlobal = { (CFont *)g_globalFontData, (CTexDict *)g_fontTexDictGlobal, 0x10100 };      // 0x003E7B98
SBitmapFont g_fontSmall  = { (CFont *)g_smallFontData,  (CTexDict *)g_fontTexDict1,      0x4100 };       // 0x003E7BA4
SBitmapFont g_fontHead   = { (CFont *)g_headFontData,   (CTexDict *)g_fontTexDict2,      0x8100 };       // 0x003E7BB0
// ==== end of data ====
