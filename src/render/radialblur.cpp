// radialblur (config/tu_split.csv tu 58, 0x2EBE0-0x32020, .CRT$XCU segment 52): render-part sets
// and view set-up of the speed/crash blur passes. Only the small helpers are decompiled so far.
// Not decompiled: 0x318E0 is not a function start (the config/ctxpack extent is a false start: the
// bytes are the tail of the code before 0x31914 that begins mid-instruction at 0x318DF).
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <xtl.h>
#include "core/conv.h"
#include "core/assign.h"                // AssignRef (esc631)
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

void __stdcall DrawPart(CGraphicsManager *gm, SBlurPart *part, unsigned short arg);   // 0x31AB0
float g_blurConst;                                                              // 0x004A1CF4
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
extern char g_blurSlotTable[];                                                  // 0x004D6C90 (ResetBlurSlotTable's EAX at 0x2F2CF)
void HudBeginBatch();                                                           // 0x1C72F0
void HudEndBatch();                                                             // 0x1C6F30
void Set2DMode(int mode);                                                       // 0x1C82E0 (mode in ESI)
void Flush2D();                                                                 // 0x1C69C0
extern unsigned int g_2dBatchCount;                                             // 0x004A1B9C
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);   // 0x1C75C0
static const int kScreenQuadModes[] = { 0, 1, 5, 2 };                           // 0x386738 (more entries follow)                                                  // 0x004D6C90

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
// The +0x70 block of InitBlurView: an inline helper (the split keeps the game's store order) that reads the audio
// time through a volatile load.
static inline void InitBlurViewTail(SBlurView *view)
{
    view->f70 = 0.5f;
    view->f74 = 0.5f;
    view->f78 = 0.9999f;
    view->f7c = 0.9999f;
    view->f80 = 0.0f;
    view->f84 = *(volatile float *)&g_audioTime;
    view->f90 = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
}

// FUNCTION: 0x0002ebe0
// esc631 6 -> MATCH: f1c stored through AssignRef (core/assign.h; the dead reference result moves `push esi` below the store).
// History (NONMATCHING esc565: chained zero stores 9, a `float *z` view 6, the Tail helper 16, the textures load first 22, a bool b30 6, a float zero local 6; driver un-escape of g_hudTextures loses 0x2F260, of g_audioTime 6; 600 s permuter 6; the decompdecomp project counts this form as a match, our harness still says differs; see the note history in git for what was tried; esc271: the only diff is `push esi` one row early (before the f1c store); the textures local removed, declared first or initialised at the load, a shared float zero for f1c/f20 and b30 = false all keep it; esc322: removing the driver's extra direct call (the game's two call sites are both in InitGlassOverlay, which the driver calls) changes nothing; class: prologue push placement among stores (same class as 0xF2010), best score 6; esc611: a 500 s permuter run reached 0 (dp) with an alias chain, reduced by hand to `SBlurView *b = view; SBlurView *a = b;` at the top, `a->f00 = 0.5f;` and `b->f1c = 0.0f;` (everything else through view): MATCH, but rejected as junk (copies of copies, no behaviour); not enough: one copy for f00 and f1c, one copy for either, two independent copies (`a = view; b = view;`), Head/Zero inline helpers alone, both or nested (all 6). So the push placement is a scheduler tie that a copy-of-a-copy breaks; the clean source keeps score 6)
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
    AssignRef(view->f1c, 0.0f);         // esc631: the dead reference result keeps `push esi` below this store (a plain store puts it one row early)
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

// esc695: CreateEffectTargets' three Create calls go through this inline helper. LTCG decides who aligns the stack on the call
// graph as written, before inlining: a function holding an 8-aligned object (Create's deleted CVec2) that is
// called from two or more places is aligned by its callers, all the way up to main; called from ONE place it
// realigns itself (`and esp,-8`), which is what the game's Create does. With three direct calls ours lost the
// `and esp,-8` as soon as main was referenced in the whole-program link (docs/research/batches/esc695.md).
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
void CGraphicsManager::Func_2EE70()
{
    char *base = (char *)this;
    FreeViewSlot(base + 0xE8);
    FreeViewSlot(base + 0x188);
    FreeViewSlot(base + 0x368);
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

struct CFont;
// The three linked-in bitmap fonts: font, texture dictionary (a packed image) and the image's size (read by
// CGraphicsManager::Construct 0x3C8A0). i9b: nine separate variables, not an array of structs: VC moves the load of a
// plain global over stores through pointers, but leaves the load of an array / struct element where it is written.
extern CFont    *g_globalFont;                                                  // 0x003E7B98
extern CTexDict *g_globalFontDict;                                              // 0x003E7B9C
extern CFont    *g_smallFont;                                                   // 0x003E7BA4
extern CTexDict *g_smallFontDict;                                               // 0x003E7BA8
extern CFont    *g_headFont;                                                    // 0x003E7BB0
extern CTexDict *g_headFontDict;                                                // 0x003E7BB4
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
    v->t68[3] = g_k3A7950;                  // the game reads the .rdata object, not a pool literal (esc370)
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
static __forceinline void LoadBlurFont(CFont **slot, CTexDict *dict, const char *name)     // m29r: name by value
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

// FUNCTION: 0x0002ef90 (m36x 16 -> 0, 15 builds, computed with tools/schedorder.py: which pointer each store goes through decides its aliases and so its
// priority; plain C++. m29r 22 -> 16, plain C++: name by value, fonts through their own pointer, tune values group by group. Older history: 22; m8r unchanged, ~33 forms: a dead CVec2 aligns the frame (112), a dead plain struct 22, borders 30; m4b unchanged, 19 forms: 22-43;m2b unchanged, 9 forms; i9b 37 -> 22: the fonts are nine plain variables, not SFontSlot g_fontSlots[3]: the four early font
// loads are then the game's. Left: the xorps in front of the four c0 stores, the font name's load three stores earlier, and
// XMM1 / XMM2 alternating over the tune loads (f18 written after f10 gives that, but moves the g_globalFont load: 24). h2f: 185 climber builds over statement order and operand forms, best 36, not landed. h1f (37 holds): font0 read at its store or through a reference 43, the font name
// through a reference 44, i38 as members 45-52, the v1c zeros before c0 43. f42k 45 -> 37: `g_blurTune.f18 = 1.0f` written after f10 (tools/stmtsweep.py; 27 of
// 83 moves of the tune stores give the same 37): the emitted store order is unchanged, the 0.96 / 0.816 loads
// alternate XMM2 / XMM1 as the game's; a second pass (c0[3] stored first) 35, not kept. esc638 56 -> 45: AssignRef on the v1c.x/v1c.y zero stores (54 single/pair
// variants over the head stores; only the pair moved it), c0 stored one by one; left: the xorps still after the c0
// stores (game first after the call), the font-slot loads (below); AssignRef on c0/0x3B0/b0c/v28/v30 on top: 45-80. Older: structure, frame, registers and the font blocks match; only scheduling differs: the game loads the font-table dict/font pointers (esi/edx/ecx) early between the first stores, ecx from [3E7B98] after the tune stores and eax=[3E7BA4] after the -1 stores, ours loads them right before the font stores; tried: CONV_STACK(gm), pad24, slot pointer reload per font, unescaped font table with dynamic init, hoisted locals for dict0/font0..2; esc370: dict0 + font2 locals at the font0 line (70), before v30 (83), before the +0x3B0 store (91), dict0 alone (56); c0[0..3] stored one by one (56: the game stores +0x38 first, ours +0x3C); escaping g_fontSlots (56), escaping the font-name pointers (64), giving them a dynamic initialiser (56); SetBlurTimes t68[3] now reads g_k3A7950 like the game (neutral); in ours g_globalFontName is the early load and the slot loads come late, in the game the reverse; best score 56)
// Sets up the manager's blur effects: the debug vertex shader, the effect render targets, the view
// defaults, the global blur tuning values and the three bitmap fonts, then selects view 0.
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
    v->i38[0] = 0;                          // m36x: as members of v they do not alias v's later stores
    v->i38[1] = 0;
    v->i38[2] = 0;
    v->i38[3] = 0;
    {
        SVec2f &origin = ((SBlurEffectsView *)gm)->v1c;     // m29r: a second base name replaces esc638's AssignRef pair
        origin.x = 0.0f;
        origin.y = 0.0f;
    }
    v->v28 = v->v1c;
    *(int *)(self + 0x3B0) = 0;
    *(int *)(self + 0x3B4) = 0;
    v->b0c = 0;
    v->b0f = 0;
    v->v30 = v->v28;
    // m29r: group by group, the second group first: every load and store then has the game's register and address.
    // The first group first scores the same 16, but its stores are crossed (f10 where the game writes f00).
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
    // m36x: the two blur views (as in InitGlassOverlay) are bases of their own: +2 height for every store above them
    ResetBlurScale((SBlurView *)(self + 0x1D0));
    ResetBlurScale((SBlurView *)(self + 0x270));
    CFont **fonts = v->fonts;               // m29r: through their own pointer the font stores stay behind the float stores
    fonts[0] = g_globalFont;
    ((SBlurEffectsView *)gm)->b49 = 0;      // m36x: another base than v: one successor more for the i38 stores
    fonts[1] = g_headFont;
    fonts[2] = g_smallFont;
    LoadBlurFont(&v->fonts[0], g_globalFontDict, g_globalFontName);
    LoadBlurFont(&v->fonts[1], g_headFontDict, g_headFontName);
    LoadBlurFont(&v->fonts[2], g_smallFontDict, "SmallFont");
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

// FUNCTION: 0x0002f380
// esc622: MATCH (17 -> 0) with width/height/depth written through one `int *wh` slot at +0x108: the depth
// store then stays before the ratio store (a depth-only slot left 7). History of the earlier attempts:
// (regalloc/scheduling of the view-slot base and raster loads; tried: raw offsets, SGmView at this, int-arithmetic slot address, flag store last (57->53), SGmViewSlot array at this+0x90 (53->36); esc154: the slot written out at every use, `((SGmViewSlot *)(self + 0x90))[view].f`, gives the game's base ESI = this + view*0xA0 with +0x90 folded into each displacement (36 -> 17; a `views` array-pointer local stays 36); left: the tail schedule (game: h store and depth load before `xor eax,eax; test ebp,ebp`, ours after; flag first 27, `view ? 1 : 0` and re-reading +0x374 17); best score 17; esc310: the ddc import had moved the flag store before aspect/ratio and swapped them (28); restored ratio, aspect, flag (17); tried: ratio-first declaration, `bool split` local before the stores (24); esc580: `int split` local at each of 6 positions 17 (bool 24), depth local before the stores 32 / mid 17, w/h locals, a view pointer, `!!view`, float/unsigned/pointer depth copies, CONV_EXPOSE on aspect/ratio: all 17)
// Sets up view `view`'s sub-rasters (the full back buffer, plus the second one if present) and
// records its size, aspect ratios and depth value; remembers whether it is a split (non-zero) view.
void CGraphicsManager::SetView(int view)
{
    RwRect rect;
    rect.x = 0;     // the ddc body zeroed a dead copy here and left x uninitialised (MVP: race never started)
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
    int *wh = &((SGmView *)(self + view * 0xA0))->width;   // esc622: width, height, depth through one slot
    wh[0] = rect.w;
    wh[1] = rect.h;
    wh[2] = *(int *)(self + 0x390);                         // depth (+0x110)
    ((SGmView *)(self + view * 0xA0))->ratio = ratio;     // the game stores ratio (+0x104) before aspect
    ((SGmView *)(self + view * 0xA0))->aspect = aspect;
    *(int *)(self + 0x50) = (view != 0);    // the game's setne, stored last
}

// FUNCTION: 0x0002f480 ?SetSplitViews@CGraphicsManager@@QAEXXZ
// esc622: MATCH (16 -> 0) with each view's depth written through a named `int *` slot (the esc590 lever);
// the width/height/depth `int *` slot and a ratio/aspect `float *` slot also MATCH, an aspect slot stays 16.
// History: (score 16 (esc341, from 55): width read before height/half in the top/bottom arm (the game's w in EDI under a local push edi: w is live across the cdq, so it cannot take EDX; 55 -> 25), views written through SGmViewSlot at self + 0x90 (+1 for the second; as SetView 0x2F380, esc154; the +0x370/+0x190 raster loads then stay after the stores, 25 -> 16); left: both views' depth store (+0x110/+0x1B0) sinks below the ratio store, the game keeps it before (SetView's open tail issue too); tried (esc341): one loop over the two views (54), inline helper per view (25), depth via this (25), width/height via int pointers (17 lines), depth before/after/last, aspect before ratio (all worse); earlier: rect declaration order, float locals first, RwRect[2] array, x/y store order; esc580: the same store-sink as SetView, whose esc580 forms (depth local/type, CONV_EXPOSE of the spilled aspect) all left it unchanged)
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
            aspect = g_k3A55F8;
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
    int *d1 = &v1->depth;               // esc622: the depth store through a named slot stays before ratio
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
// Turns the offsets of a freshly loaded model block into pointers (buffer = ESI).
// The blur-file fix-up goes through a pointer to the entry (RelocBlob): indexed `f->blob[k]` fields are
// disjoint to the scheduler, which hoisted blob[1]'s flags load above blob[0]'s store; through a pointer
// it keeps the game's store-then-load order. (The list16c0 SIB pair follows the same edit.)
bool FixupLoadedModel(void *buffer)
{
    SLoadedModel *model = (SLoadedModel *)buffer;
    if (model->tex) {
        model->tex = (CPackedTexture *)((char *)model->tex + (int)model);
        model->tex->Fixup();
    }
    for (int n = 0; n < 5; n++) {
        if (model->blur[n]) {
            SModelBlurFile *blurFile = (SModelBlurFile *)((char *)model->blur[n] + (int)model);
            model->blur[n] = blurFile;
            RelocateBlurFile(blurFile);
            RelocBlob(&blurFile->blob[0], blurFile);
            RelocBlob(&blurFile->blob[1], blurFile);
            RelocateSetInline(&blurFile->set60);
        }
    }
    if (model->setA) {
        model->setA = (SBlurSet *)((char *)model->setA + (int)model);
        RelocateSetInline(model->setA);
    }
    if (model->setB) {
        model->setB = (SBlurSet *)((char *)model->setB + (int)model);
        RelocateSetInline(model->setB);
    }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 6; j++)
            if (model->tab1664[i][j])
                model->tab1664[i][j] += (int)model;
    if (model->p16c4)
        model->p16c4 += (int)model;
    if (model->list16c0) {
        model->list16c0 += (int)model;
        for (int i = 0; i < model->count16c8; i++)
            *(int *)(model->list16c0 + i * 12 + 8) += (int)model;
    }
    int *table = model->tab1060;
    table[0] += (int)table;
    table[1] += (int)table;
    table[2] += (int)table;
    table[3] += (int)table;
    table[4] += (int)table;
    for (int i = 0; i < 2; i++) {
        if (model->cfg[i]) {
            model->cfg[i] = (CEngineSoundCfg *)((char *)model->cfg[i] + (int)model);
            model->cfg[i]->Relocate();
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
// restores the default radial-blur level tables.
bool ResetBlurSlotTable(void *table)
{
    int *slots = (int *)table;
    for (int slot = 0; slot < 6; slot++)
        if (slots[slot] == -1)
            slots[slot] = 0;
    g_blurTabC = 0.225f;
    g_blurTabD = 0.925f;
    g_blurTabA = 0;
    g_blurTabB = 0;
    for (int level = 0; level < 8; level++) {
        g_blurLevelLo[level] = g_k3A69C4;
        g_blurLevelMid[level] = g_k39B2B0;
        g_blurLevelHi[level] = 0.7f;
    }
    *((char *)table + 0x18) = 0;
    return true;
}

// FUNCTION: 0x000302a0
// (esc292: MATCH with t = 1 - b computed from the pool constant in its own statement BEFORE `one` is declared:
// both are stack locals whose address escapes (CVec4 + float takes a reference), and their stores follow
// statement order; b = 1.0f - b with the literal first scores 17, `one` first 18. esc254: the pool read
// instead of the literal hoists the 1.0 load to the top.)
// Builds a 3x3 rotation-like matrix (row 3 zero, the w column left unset) from the direction `n`:
// diagonal 1 - (1 - n) * (1 - b), off-diagonals n * a with alternating signs.
CMatrix BuildDirectionMatrix(const CVec4 *n, float a, float b)
{
    float t = g_k3B168C[0] - b;
    const float one = g_k3B168C[0];
    CVec4 d = -*n;
    d = d + one;
    d *= t;
    CVec4 e = *n * a;
    CMatrix m;
    m.row[0].x = one - d.x;
    m.row[0].y = e.z;
    m.row[0].z = -e.y;
    m.row[1].x = -e.z;
    m.row[1].y = one - d.y;
    m.row[1].z = e.x;
    m.row[2].x = e.y;
    m.row[2].y = -e.x;
    m.row[2].z = one - d.z;
    m.row[3].v = _mm_setzero_ps();
    return m;
}

// FUNCTION: 0x00031330
HEADER_INLINE(CVec4 TransformDirection(const CMatrix &m, const CVec4 &p))

// FUNCTION: 0x000313e0
// Builds the symmetric 4x4 matrix of an order-2 spherical-harmonic irradiance fit (Ramamoorthi and
// Hanrahan's constants) from nine coefficients; returns `out`.
CMatrix *BuildBlurMatrix(CMatrix *out, const void *shCoefficients)
{
    const float *L = (const float *) shCoefficients;
    CVec4 unused;
    struct SMat16 { float f[16]; } irradiance;
    unused.v = _mm_setzero_ps();
    irradiance.f[0] = 0.429043f * L[8];
    irradiance.f[1] = 0.429043f * L[4];
    irradiance.f[2] = 0.429043f * L[7];
    irradiance.f[3] = 0.511664f * L[3];
    irradiance.f[4] = 0.429043f * L[4];
    irradiance.f[5] = -0.429043f * L[8];
    irradiance.f[6] = 0.429043f * L[5];
    irradiance.f[7] = 0.511664f * L[1];
    irradiance.f[8] = 0.429043f * L[7];
    irradiance.f[9] = 0.429043f * L[5];
    irradiance.f[10] = 0.743125f * L[6];
    irradiance.f[11] = 0.511664f * L[2];
    irradiance.f[12] = 0.511664f * L[3];
    irradiance.f[13] = 0.511664f * L[1];
    irradiance.f[14] = 0.511664f * L[2];
    irradiance.f[15] = 0.886227f * L[0] - 0.247708f * L[6];
    *(SMat16 *) out = irradiance;
    return out;
}

// FUNCTION: 0x000313a0
// Queues `id` once on the list of slot `slot` and records its value.
// h1f: `extern inline`: a COMDAT in the game (its callers in render_006 reload ECX = 0).
extern inline void BlurSlotSet(int slot, int id, int value)
{
    if (!g_blurSlotQueued[slot + id * 4]) {
        int n = g_blurSlotCount[slot];
        g_blurSlotList[slot + n * 4] = id;
        g_blurSlotQueued[slot + id * 4] = 1;
        g_blurSlotCount[slot] = n + 1;
    }
    g_blurSlotValue[slot + id * 4] = value;
}

// 0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource in EDI under LTCG), declared by
// its library name so that the whole-program link binds it (f41b / f41c: a plain `D3D_DestroyResource` stays
// unresolved there, an opaque cdecl call).
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// FUNCTION: 0x00031800
// Unbinds the index buffer and both vertex streams and puts the RenderWare stage-0/1 texture
// states back to the plain (untextured) defaults after the radial blur pass.
void ResetBlurDeviceState()
{
    char *device = (char *)D3D__pDevice;    // 0x0035FB48 (b4x: the library's own name, one object)
    // Release the bound index buffer (D3D refcount lives in the top bits of the resource flags;
    // the decrement is tested in place to match the game's code).
    unsigned int *indexBuffer = *(unsigned int **)(device + 0xf98);
    if (indexBuffer) {
        indexBuffer[2] = *(unsigned int *)(device + 0x2c);
        unsigned int *boundBuffer = *(unsigned int **)(device + 0xf98);
        if (((*boundBuffer -= 0x80000) & 0x78ffff) == 0)
            D3D::DestroyResource((D3DResource *)boundBuffer);
    }
    *(unsigned int *)(device + 0xf98) = 0;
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

// RwXbSetRenderState (rw/rwcore.h) expanded where the game expands it: that body is over the compiler's inline
// budget, which left the later sites of DrawPart and 0x303D0 as calls (in the whole-program link at least).
static __forceinline void SetRenderStateInline(RwUInt32 state, RwUInt32 value)
{
    if (!g_rwXbRenderStateDirty[state]) {
        g_rwXbRenderStateDirty[state] = 1;
        g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = state;
        g_rwXbRenderStateNumDirty++;
    }
    g_rwXbRenderState[state] = value;
}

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
// FUNCTION: 0x00031ab0 (MATCH, l3b 21 -> 0: `r = part ? one / d : one / d` in both arms, a ternary with equal arms. h2f: 219 climber builds over statement order and expression forms, none under 21. regalloc; stack slots now = game (f.w stored inside each arm, g/env block-scoped, LightDraw arg is the low word of f10: movzx); round 30: the arm-1 store at 0x31C48 is e.w (PS c14.a); left: XMM ties in 1/(1-a)*0.25*b (game 1.0=XMM2, d=XMM1, result XMM0; ours 1.0=XMM1, d=XMM0, result XMM2), mask copy `mov cl,al` (ours re-reads [ebx+0x18]), arm-1 tune pointer reuses ESI; tried: shader handles via g_graphicsManager vs gm, arm order, mask local (worse, before slot fix), local declaration orders, g at function scope, split 1/d*0.25*b (before slot fix); suspect: one-expression `f.w = 1.0f/d*0.25f*b` or a mask local now that slots match; best score 42; esc298: f stored x, y, z in source order (the game's store order; the stack-slot row goes, 21 = 16 regalloc + 5 operand, all the 1.0/d/result XMM rotation: game one=XMM2, d=XMM1, result XMM0); tried: one-expression f.w (44), `one` declared before d (21), literal 1.0f instead of `one` (21); f5c: 35 more forms, the XMM rotation is insensitive to names and scopes: all 21: f.x/f.y/f.z stored at the end of each arm (shared or block-local one/d, literals, z first), one float shared by x and the f.w chain (function scope, declared first or last, e.w through it too), `r = one; r /= d; r *= 0.25f`, `d = one; d -= a`, a/b read into locals, w as a variable, d before one, join order z,x,y / y,x,z, literal 1.0f at the join; f.z alone stored in each arm 19 (not the game's store place, not kept); worse: `0.25f * (one / d) * b` 29, d computed after r 58, `d = a` with `f.z = one - d` at the join 38, f.x/f.y right after `one` 49, members only (`f.z = 1 - a; f.w = 1 / f.z * ..`) 68. Note: the game's env copy uses f's slot ([esp+0x10]), which the block scope reproduces)
// f38m (21 holds, 14 more forms): the XMM picks read as source order one XMM1 (XMM0 holds x / the v copy), d XMM0,
// r XMM2 in ours against r XMM0, d XMM1, one XMM2 in the game. Moving the v copy behind `one` / d / r / q / f.w
// in both arms 32-65 (the copy takes XMM2 and its store moves; d still XMM0), `e.w = x` at six later places 21-46,
// `one` before i 21, d before the v copy 37. What keeps XMM0 busy at d's definition in the game is open.
// Draws one part of a blur set: binds its texture, picks the pixel shader and constants by the part's pass mask
// (gm and part on the stack, arg = the pass mask being drawn; ret 0xC).
void __stdcall DrawPart(CGraphicsManager *gmObj, SBlurPart *part, unsigned short arg)
{
    char *gm = (char *)gmObj;
    CTexture *tex = ((CTexture **)(gm + 0x334))[part->mode];
    if (tex)
        g_2dBoundTexture = tex;
    RwXbSetStageState(0, 0xB, 0);
    if (part->mask & 2) {
        RwXbSetRenderState(0x3B, part->f14);
        RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3E8));
    } else if (part->mask & arg & 0xFC) {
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
        float one;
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
            e.w = x;
            int i = *(signed char *)(gm + 0x374);
            v = *(const CVec4 *)(gm + 0x360);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            one = 1.0f;
            d = one - tune->a[i];
            float r = part ? one / d : one / d;     // matching: equal arms, only the XMM registers of one / d / r change
            float q = r * 0.25f;
            f.w = q * tune->b[i];
        } else {
            g.x = 0.0f;
            g.y = 0.0f;
            g.z = 0.0f;
            g.w = part->f4;
            SetRenderStateInline(0x3B, 1);
            BlurSlotSet(0, 0xB, 4);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3D8));
            D3DDevice_SetPixelShaderConstant(0xD, &g, 1);
            LightDraw(6, (unsigned short)part->f10, part->off_c);
            RwXbSetPixelShader(*(DWORD *)((char *)&g_graphicsManager + 0x3DC));
            v = *(const CVec4 *)(gm + 0x350);
            SBlurTuneTab *tune = *(SBlurTuneTab **)(gm + 0x370);
            one = 1.0f;
            d = one - tune->f68;
            float r = part ? one / d : one / d;     // matching: as above
            float q = r * 0.25f;
            f.w = q * tune->f6c;
            e.w = g_k3A5600;
        }
        f.x = one;
        f.y = one;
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
void __stdcall DrawBlurParts(CGraphicsManager *gm, int unused1, const CMatrix *view, SBlurSet *set,
                             float unused2, unsigned short mask, unsigned short arg)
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

// FUNCTION: 0x000315c0
// (f42b 54 -> MATCH: the result is first copied into a second CMatrix `t = *p` (four loads whose stores to t die
// later, which pins the loads ascending and ahead of every multiply), the rows are scaled 3..0 into CVec4 values
// with the by-value `operator*(float)` (not `*=` in place: 34) and written to m row by row at the end. History:
// the game loads all four rows of the 0x313E0 result into XMM0-3 before any scale and stores them back ascending; ours copies and scales row by row (store after each load); scale is re-stored per use to a temp in both; tried: CMatrix-returning stand-in (slot pushed), pointer stand-in with m=*p / in-place p->row, descending row order (77), copy into temp t then m=t (98), CVec4 row locals (223), ascending row order after m=*p (57, best); suspect: copy-assign scheduling of the CMatrix operator=; best score 57; now 54 (drift); esc341 tried: CMatrix by value into a scaling inline (C2719: aligned parameter), inline with a CMatrix copy and row *= (148, rep movsd), __m128 r[4] loops (87, array stays in memory); class: our single-use row loads are forward-substituted to their multiplies, the game's are not)
// Sets up the blur geometry: the shader constant block at c0x60 is the source's matrix scaled by
// `scale`, and the object's two vertex buffers are bound to streams 0 and 1.
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale)
{
    CMatrix m;
    g_blurConst = constant;
    const CMatrix *p = BuildBlurMatrix(&m, 0x5C + (const char *) src);
    CMatrix t;
    t = *p;
    CVec4 r3 = t.row[3] * scale;
    CVec4 r2 = t.row[2] * scale;
    CVec4 r1 = t.row[1] * scale;
    CVec4 r0 = t.row[0] * scale;
    m.row[0].v = r0.v;
    m.row[1].v = r1.v;
    m.row[2].v = r2.v;
    m.row[3].v = r3.v;
    D3DDevice_SetVertexShaderConstant4(0x60, &m);
    D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)((char *) geo + 0x48), 0x18);
    D3DDevice_SetStreamSource(1, (D3DVertexBuffer *)((char *) geo + 0x54), 8);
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
// block into vertex shader constant 0x6C and copies four of its words into the lights block.
void SetupModelBlur(SModelBlurLights *blurLights)
{
    CVec4 blurColour = *(const CVec4 *)((char *)&g_graphicsManager + 0x660);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x40, 1);
    g_rwXbStageTexture[1] = g_blurStageTex;
    D3DDevice_SetVertexShaderConstant1(0x6C, &blurColour);
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    const DWORD *manager = (const DWORD *)&g_graphicsManager;
    blurLights->lights[0] = manager[0x44 / 4];
    blurLights->lights[1] = manager[0x38 / 4];
    blurLights->lights[2] = manager[0x3C / 4];
    blurLights->lights[3] = manager[0x40 / 4];
}

// FUNCTION: 0x00031920
// Pushes the view's rotation/translation (w column forced to 0,0,0,1) and its product with the
// graphics manager's matrix at +0x580 to vertex constants 0x70 and 0x74, both transposed.
// (The two transposes are XGMatrixTranspose inlined from xgraphicsltcg.lib.)
void SetBlurConstants(const CMatrix *view)
{
    float viewMatrix[16];
    viewMatrix[0] = view->row[0].x;  viewMatrix[1] = view->row[0].y;  viewMatrix[2] = view->row[0].z;  viewMatrix[3] = 0.0f;
    viewMatrix[4] = view->row[1].x;  viewMatrix[5] = view->row[1].y;  viewMatrix[6] = view->row[1].z;  viewMatrix[7] = 0.0f;
    viewMatrix[8] = view->row[2].x;  viewMatrix[9] = view->row[2].y;  viewMatrix[10] = view->row[2].z; viewMatrix[11] = 0.0f;
    viewMatrix[12] = view->row[3].x; viewMatrix[13] = view->row[3].y; viewMatrix[14] = view->row[3].z; viewMatrix[15] = 1.0f;
    XGMATRIX viewProduct;
    XGMatrixMultiply(&viewProduct, (XGMATRIX *)viewMatrix, (XGMATRIX *)((char *)&g_graphicsManager + 0x580));
    XGMatrixTranspose((XGMATRIX *)viewMatrix, (const XGMATRIX *)viewMatrix);
    XGMatrixTranspose(&viewProduct, &viewProduct);
    D3DDevice_SetVertexShaderConstant4(0x70, &viewProduct);
    D3DDevice_SetVertexShaderConstant4(0x74, viewMatrix);
}

// FUNCTION: 0x00031e70
// Draws the parts of a set that intersect `partMask` with a palette of `matrixCount` matrices: each matrix is transposed and its
// first three rows go to vertex constants 0xA7.. (D3DDevice_SetVertexShaderConstant inlined from d3d8ltcg), then
// constants 0xA4..0xA6 get an identity 3x4. view in EAX, matrixCount in ECX; the rest on the stack (ret 0x1C).
void __stdcall DrawBlurPartsSkinned(CGraphicsManager *gm, int unused1, const CMatrix *view, int matrixCount, SBlurSet *set,
                                    float unused2, unsigned short partMask, unsigned short partArg, const CMatrix *matrices)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    CONV_STACK(set);
    SetBlurConstants(view);
    RwXbSetVertexShader(*(unsigned long *)((char *)&g_graphicsManager + 0x3D4));
    CVec4 palette[8 * 3];
    CVec4 transposed[4];
    for (int i = 0; i < matrixCount; i++) {
        XGMatrixTranspose((XGMATRIX *)transposed, (const XGMATRIX *)&matrices[i]);       // xgraphicsltcg.lib, inlined by LTCG
        palette[i * 3 + 0].v = transposed[0].v;
        palette[i * 3 + 1].v = transposed[1].v;
        palette[i * 3 + 2].v = transposed[2].v;
    }
    D3DDevice_SetVertexShaderConstant(0x47, palette, matrixCount * 3);
    CVec4 identity[3];
    identity[0].v = _mm_setzero_ps();
    identity[1].v = _mm_setzero_ps();
    identity[2].v = _mm_setzero_ps();
    identity[0].x = 1.0f;
    identity[1].y = 1.0f;
    identity[2].z = 1.0f;
    D3DDevice_SetVertexShaderConstant(0x44, identity, 3);
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & partMask) != 0)
            DrawPart(gm, &set->parts[i], partArg);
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
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
struct CModelBlurState;
template <class T> static inline T &MvpF(const void *p, int off) { return *(T *)((char *)p + off); }

static __forceinline void Mvp_DrawParts(const CMatrix *view, SBlurSet *set, void *state, int pass, unsigned short mask, unsigned short arg)
{
    DrawBlurParts((CGraphicsManager *)state, (pass == 1) ? 2 : 0, view, set, 1.0f, mask, arg);   // ((p != 1) - 1) & 2
}

// esc44: DrawModelAtLod is an aligned (`and esp,-16`) caller; calling DrawBlurPartsSkinned 0x31E70 directly from it moved
// the callee's matrix (EAX) to the stack and cost its match. The wrapper holds no aligned object.
static __forceinline void SkinnedDraw(const CMatrix *view, int count, CGraphicsManager *gm, int unused1, SBlurSet *set,
                                      float unused2, unsigned short mask, unsigned short arg, const CMatrix *matrices)
{
    DrawBlurPartsSkinned(gm, unused1, view, count, set, unused2, mask, arg, matrices);
}

// The car manager's pool of detached parts (g_carMgr + 0xD3380, 64 x 0x4E0; in-use bits at g_carMgr + 0xE9C98 =
// 0x734FA8), as CarMgrCall (vehicle/surfaces.cpp) walks it.
struct SPartOwner { char pad000[0xCC4]; void *m_damage; };      // +0xCC4: the block the part came from
struct SPartPoolEntry
{
    char          pad000[0x204];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x2B0 - 0x208];
    SPartOwner   *m_owner;              // +0x2B0
    char          pad2B4[4];
    short         m_part;               // +0x2B8 index into the block's attached-part list
    unsigned char m_state;              // +0x2BA 2 = flying
    char          tail[0x4E0 - 0x2BB];
};
struct SPartPoolMgr
{
    char             pad0000[0xD3380];
    SPartPoolEntry   m_parts[64];       // +0xD3380
    char             padE6B80[0xE9C98 - 0xE6B80];
    unsigned __int64 m_used;            // +0xE9C98
};
struct CCarMgr;
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310

// The game reads every product's result from its return slot (never through EAX): a forwarder (esc179).
static __forceinline CMatrix MatMul(const CMatrix &a, const CMatrix &b)
{
    return a * b;
}

// One LOD of a drawn model as its part sets; the attached parts a block lists at +0x1024; a skinned panel's two matrices.
struct SDrawLod { SBlurSet *body; SBlurSet *panels[6]; SBlurSet *wheels[3]; SBlurSet *attached[1]; };
struct SAttach { char pad00[0xC]; signed char kind; char pad0D[3]; CMatrix m; };
struct SAttachList { signed char count; char pad01[7]; SAttach *items; };
struct SMatrixPair { CMatrix m[2]; };

// h11b 917 -> 28: (1) the parameter order of the draw callees: DrawBlurParts / DrawBlurPartsSkinned take the graphics
// manager and the cull mode BEFORE the matrix (`lea eax,[matrix]` is evaluated before `push gm`: 284 -> 92), SetBlurGeometry
// the source before the geometry (-2); (2) each panel's set is read again at its draw, not held in a local (917 -> 752 with
// the attached parts read through the block each time -> 710); (3) one function-wide `int i` (-156), order[6] / dist[6]
// (-79), the swap with both temporaries first (-40); (4) c / scale in their own block; (5) the cull-off write once per arm of
// the state[0x375] test (-15); (6) one matrix W for the attached and the detached parts, declared after their pass (-45).
// Behaviour (h11b): the detached pool parts are drawn with cull mode 2 (`push 2` at 0x30FCE), i.e. pass 1; this source passed pass
// 2 (cull mode 0). h13b 28 -> MATCH: the view's matrix pointer goes in a local before its position row is copied (-16), and
// the wheel's `sel` is set before the matrix copy (-12).
// w48h 1016 -> 917 (0 lost in the TU): (1) the placement's pass byte (+0x5B) is NOT held in a `vis` local: the game re-reads
// `mov al,[edi+0x5b]` at each of its uses (the test, then again for `(pass == 1) ? 2 : 0` / the Mvp_DrawParts pass argument),
// because the char read cannot be kept across the dword stores of the inlined render-state writes and the calls; the local
// copy (CSE'd in AL) cost 82 points (1016 -> 934); (2) `idx = pl[0x59]` is read before `if (pal)`, as the game's
// `movsx ecx,[edi+0x59]` sits above the je (-15); (3) statement order tab store, arg, model (-2). Tried, no change (934):
// wheel sets through a `SBlurSet **` view (`wheelSets[2]` tests): the game's `mov ecx,[ebx+0x24]; test ecx,ecx` instead of
// our `cmp [edx+0x24], eax` is not the source form. Left (917): lo / pl / blk live in EDI / ESI / EBX (the game: EBX / EDI /
// ESI) and the loop counters sit in registers where the game keeps them at [esp+0x10] (the pool walk then loads m_used into
// registers, the game `and eax,[0x734fa8]`); the game's join after the body draw has a dead `mov al,[state+0x375]; test al,al`
// (a state[0x375] test whose both arms are the same cull-mode write); frame 0x2F4 vs 0x304.
// FUNCTION: 0x000303d0 (h13b MATCH, notes above; earlier history: w48h 1016 -> 917; w42a 1053 -> 1016 (whole-program relink 1059 -> 1022, DrawModel 0x18DE00 still MATCH): the LOD walk's down loop sits inside `if (!lo) { slot = &lods[lod]; while (!lo && lod > 0) .. }` (the game's `jmp` over the second loop's test and the `lea` after it: -18); the wheel / panel loop bounds are re-read from the model (`i < MvpF<signed char>(model, 0xD)`: the game reloads the byte after each call, `movsx edx,[ecx+0xd]`) and the wheel spin is tested with core/maths.h Abs(*spin) twice through a pointer (fld/fabs/fstp twice: -11 with the re-read bound); state / blk / pl are macros over the three parameters, so VC re-reads the stack parameters as the game does (-8; a local copy of each keeps a register). Tried, no gain: one function-scope `int i` for all loops (1019: the counters stay in EBX in the wheel / pool loops, the game keeps them at [esp+0x10] and gives EBX to lo there), `pool->m_used & (1ULL << i)` (same: the game's `and eax,[mem]` form needs the registers to be busy), dist / order declaration order. Left: register homes (game pl EDI, model ESI, lo EBX in the tail with the loop counters in memory, state ECX); g12:lod = EAX as in the game (was ECX; DrawModel 0x18DE00 matches in the whole-program relink again): the LOD walk works the slot out again from lod between the up and the down loop (`slot = &lods[lod]`, the game's second `lea ecx,[esi+eax*4+0x4c]`); with one pointer walked through both loops the slot took EAX and lod ECX. `arg` is a 16-bit local (the game's `movzx bx,bl; mov word [esp+0x24],bx`); the game pushes that slot as a dword, so the draw functions' `arg` is an unsigned short (DrawPart 0x31AB0 masks it as one): retyping DrawPart / DrawBlurParts / DrawBlurPartsSkinned is open, ours widens with movzx in the wrappers. Tried: fully indexed walk `lods[++lod]` (EAX too, but no slot pointer: 1079), the down loop inside `if (!lo)` with a break (1080), a union word view of a pointer (scalarised to a dword: no change); w32a 1765 -> 1067(docs/research/batches/w32a.md): the detached-part pool walk written (g_carMgr part pool, as CarMgrCall), RenderState writes as an if/else of two inlined copies (SetRenderStateInline: the body is over the inline budget), `M = *placement` assigned (movaps), parts[6] and one shared `rot` matrix (frame 0x304 = the game's), panel distance as CVec4 subps + LengthSq, MatMul forwarder (result read from the return slot), product results ASSIGNED to declared locals (T, wheel/part W), panel loop `s >= 3` copy first, switch (3: pass 1, 4: skip), LOD search as a pointer walk with no null test; left: register roles (game pl=EDI model=ESI lo=EBX, state/block re-read from the parameters), `arg` is a word local in the game (high half stale), the wheel `sel` test uses the asm Abs twice in the game (Abs(*spin) gives the shape but 1180: the temporaries take other slots), dist[]/order[] slots 0x30/0x18 in the game (ours 0x50/0x30), the pool test reads `and eax,[0x734FA8]` memory operands in the game (ours loads m_used into registers); fields are raw MvpF offsets)
// TODO(merge): the placement/block/model records have no struct yet; MvpF reads them by offset.
void __stdcall DrawModelAtLod(CModelBlurState *stateArg, CMatrix *placement, void *block, int lod)
{
#define state ((char *)stateArg)
#define blk ((char *)block)
#define pl ((char *)placement)
    // k1: one counter for every loop below, first used just before `model`: the order of their two reloads at 0x308B4 follows the
    // symbol numbers modulo 64 (tools/padscan.py), and it is wrong at 4 of 64 pads here, at 16 with `i` declared at the loops.
    int i = 0;
    char *model = MvpF<char *>(pl, 0x40);
    unsigned short arg = (unsigned char)(MvpF<unsigned char>(pl, 0x58) & 0xFC);
    MvpF<void *>(state, 0x370) = &g_blurTabA;
    MvpF<char>(state, 0x374) = MvpF<char>(pl, 0x59);
    CMatrix M;
    M = *placement;
    if (!MvpF<char>(pl, 0x5B) && !MvpF<char>(blk, 0x1022))
        return;
    char **lods = (char **)(model + 0x4C);                          // the nearest present LOD, then the nearest lower one
    char **slot = &lods[lod];
    char *lo = *slot;
    while (!lo && lod < 4) {
        lo = *++slot;
        lod++;
    }
    if (!lo) {
        slot = &lods[lod];                                           // (the game works the slot out again from lod)
        while (!lo && lod > 0) {
            lo = *--slot;
            lod--;
        }                                                            // (the game does not test for "no LOD at all")
    }

    const SDrawLod *sets = (const SDrawLod *)lo;
    {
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
        SetBlurGeometry((const SBlurGeometrySrc *)pl, (SBlurGeometry *)lo, c, scale);
    }
    char *pal = MvpF<char *>(model, 0x60);
    int idx = MvpF<signed char>(pl, 0x59);
    if (pal) {
        MvpF<char *>(state, 0x334) = pal;
        if (idx <MvpF<unsigned char>(pal, 0x69))
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14 + idx * 4));
        else
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14));
    } else {
        MvpF<char *>(state, 0x334) = 0;
    }
    SetPartMode(MvpF<SBlurSet *>(lo, 0), MvpF<unsigned char>(blk, 0x1014));
    static const __declspec(align(16)) float kAxisZ[4] = { 0.0f, 0.0f, 1.0f, 0.0f };   // 0x3FB780
    static const __declspec(align(16)) float kAxisX[4] = { 1.0f, 0.0f, 0.0f, 0.0f };   // 0x3FB770
    CMatrix rot;
    rot = BuildDirectionMatrix((const CVec4 *)kAxisZ, MvpF<float>(pl, 0x44), MvpF<float>(pl, 0x48));
    CMatrix T;
    T = MatMul(rot, M);
    rot = BuildDirectionMatrix((const CVec4 *)kAxisX, MvpF<float>(pl, 0x4C), MvpF<float>(pl, 0x50));
    T = MatMul(rot, T);
    M = T;
    if (MvpF<signed char>(pl, 0x5B)) {
#ifdef B3_MVP_CAR_CULL_WORKAROUND
        RwXbSetRenderState(0x93, 0);
#else
        if (MvpF<char>(state, 0x375))
            SetRenderStateInline(0x93, 0x901);
        else
            SetRenderStateInline(0x93, 0x900);
#endif
        if (MvpF<char>(blk, 0x101B))
            SkinnedDraw(&M, 8, (CGraphicsManager *)state, (MvpF<signed char>(pl, 0x5B) == 1) ? 2 : 0,
                        MvpF<SBlurSet *>(lo, 0), 1.0f, 0xFF, arg, (const CMatrix *)(blk + 0x500));
        else
            Mvp_DrawParts(&M, (SBlurSet *)(lo + 0x60), state, MvpF<signed char>(pl, 0x5B), 0x3FF, arg);
    }
    if (MvpF<char>(state, 0x375))                                   // (cull off either way round: the game tests the flag again)
        SetRenderStateInline(0x93, 0);
    else
        SetRenderStateInline(0x93, 0);
    if (MvpF<char>(blk, 0x101B)) {
        const CMatrix *viewMatrix = MvpF<CMatrix *>(g_currentView, 0x68);
        const CVec4 cam = viewMatrix->row[3];
        CMatrix parts[6];
        float dist[6];
        signed char order[6];
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            const CMatrix *src = &((const CMatrix *)(blk + 0x180))[i];
            if (MvpF<signed char>(blk, 0x4B2 + i) >= 3)
                parts[i] = *src;
            else
                parts[i] = MatMul(*src, M);
        }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            CVec4 d(_mm_sub_ps(parts[i].row[3].v, cam.v));
            dist[i] = LengthSq(d);
            order[i] = (signed char)i;
        }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++)         // farthest first
            for (int j = i + 1; j < MvpF<signed char>(model, 0xC); j++)
                if (dist[j] > dist[i]) {
                    float f = dist[i];
                    signed char o = order[i];
                    dist[i] = dist[j];
                    order[i] = order[j];
                    dist[j] = f;
                    order[j] = o;
                }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            int idx = order[i];
            int pass;
            switch (MvpF<signed char>(blk, 0x4B2 + idx)) {
            case 3:
                pass = 1;
                break;
            case 4:
                continue;
            default:
                pass = MvpF<signed char>(pl, 0x5B);
                break;
            }
            SetPartMode(sets->panels[idx], MvpF<unsigned char>(blk, 0x1014));
            if (!pass)
                continue;
            if (MvpF<char>(blk, 0x101C + idx))
                SkinnedDraw(&parts[idx], 2, (CGraphicsManager *)state, (pass == 1) ? 2 : 0, sets->panels[idx], 1.0f, 0x3FF, arg,
                            ((const SMatrixPair *)(blk + 0x900))[idx].m);
            else
                Mvp_DrawParts(&parts[idx], sets->panels[idx], state, pass, 0x3FF, arg);
        }
        if (MvpF<signed char>(pl, 0x5B)) {
            M = T;
            if (MvpF<char>(blk, 0x101B))
                SkinnedDraw(&M, 8, (CGraphicsManager *)state, (MvpF<signed char>(pl, 0x5B) == 1) ? 2 : 0,
                            MvpF<SBlurSet *>(lo, 0), 1.0f, 0x300, arg, (const CMatrix *)(blk + 0x500));
            else
                Mvp_DrawParts(&M, MvpF<SBlurSet *>(lo, 0), state, MvpF<signed char>(pl, 0x5B), 0x300, arg);
        }
    }
    // Wheels: the plain placement, each wheel's blur set chosen by its spin.
    M = *placement;
    for (i = 0; i < MvpF<signed char>(model, 0xD); i++) {
        int sel = 0;
        int pass = MvpF<signed char>(pl, 0x5B);
        CMatrix W;
        W = ((const CMatrix *)blk)[i];
        if (MvpF<char>(blk, 0x4AC + i) == 3)
            pass = 1;
        else
            W = MatMul(W, M);
        const float *spin = &MvpF<float>(blk, 0x4E8 + i * 4);
        if (Abs(*spin) > 50.0f && MvpF<void *>(lo, 0x24))
            sel = 2;
        else if (Abs(*spin) > 25.0f && MvpF<void *>(lo, 0x20))
            sel = 1;
        if (pass)
            Mvp_DrawParts(&W, sets->wheels[sel], state, pass, 0x3FF, arg);
    }
    if (!MvpF<void *>(model, 0x16C0))
        return;
    int attPass = MvpF<signed char>(pl, 0x5B);
    CMatrix W;
    if (MvpF<char>(blk, 0x1023) != 1 && !MvpF<char>(blk, 0x1022)) {
        if (!attPass)
            return;
        for (i = 0; i < MvpF<SAttachList *>(blk, 0x1024)->count; i++) {
            W = MatMul(MvpF<SAttachList *>(blk, 0x1024)->items[i].m, M);
            Mvp_DrawParts(&W, sets->attached[MvpF<SAttachList *>(blk, 0x1024)->items[i].kind], state, attPass, 0x3FF, arg);
        }
    } else {
        // The car's detached parts live in the car manager's part pool: draw the ones this block owns.
        SPartPoolMgr *pool = (SPartPoolMgr *)&g_carMgr;
        for (i = 0; i < 64; i++) {
            SPartPoolEntry *p = &pool->m_parts[i];
            if (((1ULL << i) & pool->m_used) != 0 && p && p->m_owner->m_damage == block && p->m_state == 2) {
                W = *p->m_matrix;
                Mvp_DrawParts(&W, sets->attached[MvpF<SAttachList *>(blk, 0x1024)->items[p->m_part].kind], state, 1, 0x3FF, arg);
            }
        }
    }
#undef state
#undef blk
#undef pl
}

// ---- 0x2F650 RenderLoadingFrame (stand-ins in harness/b3_render_radialblur.loading.cpp) ----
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

extern bool g_feClearedFlag;        // 0x004D6B30
#define g_fe_5A3749 IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
extern CFont *g_font;                   // 0x004D6180 (g_graphicsManager+0x10)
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

// FUNCTION: 0x0002f650 ?RenderLoadingFrame@@YGXM@Z (m13r 74 -> 0: the two rule heights named in unused locals at the top. Before: m12r unchanged, 8 forms: a block border around the rules on top of the 34 form 40-65;m11r unchanged, 59 forms: `if (y > scale.y) origin->y = 0.0f; else origin->y = 0.0f;` in DrawLoadingRule 34, all 479 instructions, only the copied factor of scale.y * y left; m8r unchanged, ~32 forms of the rule helper: the game copies scale.y before the product with y; zero variable, operand orders, locals, references 74, others 162-413; m4b unchanged, 18 forms of the rule helper: CVec2 operators in the loop 624, corners as CVec2 temporaries 881;m2b unchanged, 29 forms: volatile scaling 139-413, own products 123-257, a ternary in the helper 902; 96.4%: frame, statics (guard bits of 0x754C30),
// colours and the bar quads match. Left: the two Draw2DFlatRects calls set ECX (colour) before EAX (rects), the game
// EAX first; in the rule quads the game keeps y in XMM7 and computes sy*y in a copy of sy, ours multiplies y in place.
// h9b (74 holds): 150 climber builds and 12 single forms of the rule helper (y by reference, by pointer, by index into
// s_loadingRuleY, both rules in one loop, six scaling loops, constructors), none lower.
// f42k (78 holds): the rule helper with its loop operands swapped, `*=`, y by reference, q[1] / q[3] first, the y
// components first, the scale in locals, Set(): same code; scaled on assignment without a loop 219, interleaved
// per element 273, a named y + 2 179, y scaled first in the loop 166, a do-while walk 482; stmtsweep (374 moves)
// best 76. l1b (74 holds): the bottom edge from the corner above it, a height variable, `+ zero` on any of the corners:
// 74 or 149-273. Draw2DFlatRects' set-up order is mixed over the game's 8 sites (argorder.py): not a declaration order)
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
    // Not used below, and no instruction comes from them. The compiler numbers a value where the source first names
    // it, and a product copies the factor with the later number: with the rule heights named before s_scale.y,
    // DrawLoadingRule's `scale.y * y` copies scale.y and keeps y, as the game does (m13r, 74 -> 0).
    float ruleY0 = s_loadingRuleY[0], ruleY1 = s_loadingRuleY[1];

    if (progress > 0.0f)
        s_loadingProgress = progress;
    if (g_game.b2CE62 && !g_fe_5A3749)
        g_game.input.Poll();
    D3DDevice_Clear(0, 0, 0xF3, 0, 1.0f, 0);
    g_feClearedFlag = true;
    g_graphicsManager.RenderWater(0);
    HudBeginBatch();

    // "LOADING", centred at the top of the bar.
    dark.x = 0.36f;
    dark.y = 0.6f;
    dark.z = 0.75f;
    dark.w = 1.0f;
    dark *= tint;
    float size = s_scale.y * 40.0f;
    DrawFontString(g_font, L"LOADING",
                   (320.0f - HudFontTextWidth(g_font, (const unsigned short *)L"LOADING") * size * 0.5f) * s_scale.x,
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const DWORD g_blurVSDecl[7] = {                   // 0x00387CD4
    0x20000000, 0x40320000, 0x50010000, 0x40220009, 0x40440003, 0x50010000, 0xffffffff,
};
const char *g_globalFontName = "GlobalFont";             // 0x003C84C8
const char *g_headFontName = "HeadFont";                 // 0x003C84CC
int g_blurTabA;                                          // 0x0045BB20
int g_blurTabB;                                          // 0x0045BB24
float g_blurLevelLo[8];                                  // 0x0045BB28
float g_blurLevelMid[8];                                 // 0x0045BB48
float g_blurLevelHi[8];                                  // 0x0045BB68
float g_blurTabC;                                        // 0x0045BB88
float g_blurTabD;                                        // 0x0045BB8C
DWORD g_debugVertexShader;                               // 0x00460764
bool g_blurEffectsOn;                                    // 0x004A1D28
CGraphicsManager g_graphicsManager;                      // 0x004D6170
bool g_fe_4D617E;                                        // 0x004D617E
bool g_hudWideBar;                                       // 0x004D617F
CFont *g_font;                                           // 0x004D6180
CFont *g_fontTitle;                                      // 0x004D6184
CFont *g_fontSmall;                                      // 0x004D6188
float g_screenAccumX;                                    // 0x004D618C
float g_screenAccumY;                                    // 0x004D6190
CVec2 g_screenOffset;                                    // 0x004D6198
float g_screenOffsetY;                                   // 0x004D619C
CVec2 g_screenLast;                                      // 0x004D61A0
unsigned char g_trafficDrawOn;                           // 0x004D61CD
bool g_feViewPasses;                                     // 0x004D61D2
unsigned char g_4D61D4;                                  // 0x004D61D4
float g_trafficLodFar;                                   // 0x004D61E4
float g_trafficLodNear;                                  // 0x004D61E8
float g_invViewWidth;                                    // 0x004D6290
float g_invViewWidth2;                                   // 0x004D6330
int g_gm4D64D8;                                          // 0x004D64D8
CViewCamera *g_currentView;                              // 0x004D6520
void *g_currentView2;                                    // 0x004D6524
int g_screenWidth;                                       // 0x004D652C
int g_screenHeight;                                      // 0x004D6530
RwUInt32 g_shapeParticleVS;                              // 0x004D65E0
int g_texAnimPhase;                                      // 0x004D6660
int g_texAnimTick;                                       // 0x004D6664
float g_shadowMatrix[16];                                // 0x004D66F0
float g_shadowConst[4];                                  // 0x004D6730
char g_viewFrustum[816];                                 // 0x004D67F0
int g_safeAreaLeft;                                      // 0x004D6B20
int g_safeAreaRight;                                     // 0x004D6B24
int g_safeAreaTop;                                       // 0x004D6B28
int g_netClock32;                                        // 0x004D6B2C
bool g_feClearedFlag;                                    // 0x004D6B30
void *g_blurStageTex;                                    // 0x004D6C00
// ==== end of data ====
