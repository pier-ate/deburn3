// radialblur (config/tu_split.csv tu 58, 0x2EBE0-0x32020, .CRT$XCU segment 52): render-part sets
// and view set-up of the speed/crash blur passes. Only the small helpers are decompiled so far.
// Not decompiled: 0x318E0 is not a function start (the config/ctxpack extent is a false start: the
// bytes are the tail of the code before 0x31914 that begins mid-instruction at 0x318DF).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/halves.h"
#include "core/consts/smallranges.h"
#include "core/consts/heightrange.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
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

// The file's own constants, in the game's order (row 63 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// Refractive indices, by their values (air is 1.000293, water 1.333, glass 1.5; 2.5 is near diamond's 2.42). No code of the game is known to read them.
const float krRefractionVacuum  = 1.0f;
const float krRefractionAir     = 1.000293f;
const float krRefractionDiamond = 2.5f;
const float krRefractionGlass   = 1.5f;
const float krRefractionWater   = 1.333f;
const float krRefractionNone    = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants63(float r) { return r * krRefractionVacuum + r * krRefractionAir + r * krRefractionDiamond + r * krRefractionGlass + r * krRefractionWater + r * krRefractionNone; }

void __stdcall DrawPart(CGraphicsManager *gm, SBlurPart *part, unsigned short arg);   // 0x31AB0
float g_blurConst;                                                              // 0x004A1CF4
void Flush2D();                                                                 // 0x1C69C0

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
#include "app/racetask.h"                    // g_graphicsManager.m_currentView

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

// ---- p425_net: 0x314F0 sits in this TU's range (config/tu_split.csv) but belongs to the traffic renderer ----
#include "cg1/math_001.h"                   // SphereInFrustum, CFrustumPlanes
extern const char *g_globalFontName;                                            // 0x003C84C8 "GlobalFont"
extern const char *g_headFontName;                                              // 0x003C84CC "HeadFont"
extern DWORD g_debugVertexShader;                                               // 0x00460764
extern const DWORD g_blurVSDecl[];                                              // 0x00387CD4
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
void Flush2D();                         // 0x001C69C0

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

// 0x45BB20..0x45BB8C: constant block written by ResetBlurSlotTable. Placeholder names.
extern int   g_blurTabA;                                // 0x0045BB20
extern int   g_blurTabB;                                // 0x0045BB24
extern float g_blurLevelLo[8];                          // 0x0045BB28
extern float g_blurLevelMid[8];                         // 0x0045BB48
extern float g_blurLevelHi[8];                          // 0x0045BB68
extern float g_blurTabC;                                // 0x0045BB88
extern float g_blurTabD;                                // 0x0045BB8C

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
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale);

// FUNCTION: 0x00031330
HEADER_INLINE(CVec4 TransformDirection(const CMatrix &m, const CVec4 &p))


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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const DWORD g_blurVSDecl[7] = {                   // 0x00387CD4
    0x20000000, 0x40320000, 0x50010000, 0x40220009, 0x40440003, 0x50010000, 0xffffffff,
};
const char *g_globalFontName = "GlobalFont";             // 0x003C84C8
const char *g_headFontName = "HeadFont";                 // 0x003C84CC
// The three linked-in bitmap fonts: font, texture dictionary (a packed image) and the image's size (q31x). The fonts themselves lie in front of
// this table, 0x3C84D8-0x3E7B98; they are artwork, so they stay names whose bytes come from the disc image.
struct CFont;
struct CTexDict;
extern unsigned char g_globalFontData[];                 // 0x003C84D8
extern unsigned char g_fontTexDictGlobal[];              // 0x003C9BB8
extern unsigned char g_smallFontData[];                  // 0x003E23B8
extern unsigned char g_fontTexDict1[];                   // 0x003E3A98
extern unsigned char g_headFontData[];                   // 0x003D9CB8
extern unsigned char g_fontTexDict2[];                   // 0x003DA2B8
CFont *g_globalFont = (CFont *)g_globalFontData;         // 0x003E7B98
CTexDict *g_globalFontDict = (CTexDict *)g_fontTexDictGlobal; // 0x003E7B9C
unsigned g_globalFontDictSize = 0x10100;                 // 0x003E7BA0
CFont *g_smallFont = (CFont *)g_smallFontData;           // 0x003E7BA4
CTexDict *g_smallFontDict = (CTexDict *)g_fontTexDict1;  // 0x003E7BA8
unsigned g_smallFontDictSize = 0x4100;                   // 0x003E7BAC
CFont *g_headFont = (CFont *)g_headFontData;             // 0x003E7BB0
CTexDict *g_headFontDict = (CTexDict *)g_fontTexDict2;   // 0x003E7BB4
unsigned g_headFontDictSize = 0x8100;                    // 0x003E7BB8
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
void *g_blurStageTex;                                    // 0x004D6C00
// ==== end of data ====
