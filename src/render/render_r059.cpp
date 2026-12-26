// render_r059. Part of radialblur.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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

// The file's own constants, in the game's order (row 59 of config/xcu/header_profiles.csv). The names are ours; SetBlurTimes has the
// numbers 15 to 80 in another order.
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
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
char g_blurSlotTable[0x350];                             // 0x004D6C90
void HudBeginBatch();                                                           // 0x1C72F0
void HudEndBatch();                                                             // 0x1C6F30
void Set2DMode(int mode);                                                       // 0x1C82E0 (mode in ESI)
void Flush2D();                                                                 // 0x1C69C0
extern unsigned int g_2dBatchCount;                                             // 0x004A1B9C
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);   // 0x1C75C0
static const int kScreenQuadModes[] = { 0, 1, 5, 2 };                         // 0x386738 (more entries follow)                                                  // 0x004D6C90

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/raceobj.h"
#include "render/graphicsmgr.h"
#include "cg1/math_001.h"                   // SphereInFrustum, CFrustumPlanes
bool ResetBlurSlotTable(void *table);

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
unsigned long g_blurVSProgram[34] = {                    // 0x003EAD60
    0x00082078, 0x00000000, 0x00EE001B, 0x08361800, 0x20B08800, 0x00000000, 0x00EE201B, 0x08363800, 0x20B04800,
    0x00000000, 0x00EE401B, 0x08365800, 0x20B02800, 0x00000000, 0x00EE601B, 0x08367800, 0x20B01800, 0x00000000,
    0x0047401A, 0xC4355800, 0x20B0E800, 0x00000000, 0x0620121B, 0x980013FF, 0x10A8F848, 0x00000000, 0x0060061B,
    0x3800106C, 0xE0A0F818, 0x00000000, 0x0087601A, 0xC400286A, 0xF0B0E801, 0x00000000,
};
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
struct SBlurTune                                                                // 0x004D6FE0
{
    float f00, f04, f08, f0c, f10, f14, f18, f1c;
    char pad20[5];
    unsigned char b25;
};
SBlurTune g_blurTune;                                    // 0x004D6FE0
#define g_modelBlurResetState IN_OBJECT(g_blurSlotTable, 0, int (*)[6])  // 0x004D6C90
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

#define g_fe_5A3749 IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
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
