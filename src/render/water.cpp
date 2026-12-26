// water (config/tu_split.csv tu 76, 0x3D9E0-0x42B00, .CRT$XCU segment 70): the water/off-screen
// view renderer of CGraphicsManager and its view-transform helpers. Only the small helpers are
// decompiled so far.
// Split note: the config extent of 0x41480 is 0x7F bytes; the function really runs to 0x41856
// (0x3D6 bytes; the `je 0x41856` at 0x415DD ends it), so 0x41480 is not decompiled here.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include <xtl.h>
#include <xgmath.h>
#include <xgraphics.h>
#include <xmmintrin.h>
#include "core/conv.h"
#include "core/ftoi.h"                  // FloatToInt (BloomRect's scissor truncation)
#include "core/matrix.h"
#include "game/raceobj.h"               // g_race.crashSetup2P
#include "cg1/lightconsts.h"
#include "game/eventrequest.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "rw/rwcore.h"
#include "vehicle/netsnapshot.h"
#include "track/texdict.h"
#include "core/loadqueue.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The file's own constants, in the game's order (row 79 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krCubeProbeNear = 0.2f;                                     // the clip planes of the cube map's six views
const float krCubeProbeFar  = 10000.0f;
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0

// From include/frontend/feview.h, which can't be included next to <xtl.h> (cg1/twod.h clash).
struct CFeViewRecord;
void FeViewPassA(CFeViewRecord *rec);                            // 0x41480 (record in EBX)
void FeViewPassB(CFeViewRecord *rec);                            // 0x41EC0 (record in ESI)

// (esc230) SetVSConstant4 was a src name with no body outside B3_MVP for d3d8ltcg's
// D3DDevice_SetVertexShaderConstant4 0x34F8F0 (reg in ECX, data in EDX): call that by its own name.

// The camera block copied between the live and saved copies (0x174 bytes): four 4x4 matrices,
// a 24-byte record, five vectors and a trailing dword. Placeholder layout, member-wise copies.
struct SViewMat { float f[16]; };
struct SViewRec { int d[6]; };
struct SViewBlock
{
    SViewMat m0, m1, m2, m3;
    SViewRec rec;
    CVec4    v0, v1, v2, v3, v4;
    int      last;
    SViewBlock &operator=(const SViewBlock &s);
};

// The view-constant block of the manager at +0x500 as 0x40660 fills it (placeholder names).
struct SViewConstBlock
{
    float          view[16];            // +0x00 device view matrix
    float          proj[16];            // +0x40 device projection matrix
    float          viewProj[16];        // +0x80 view * proj
    float          viewProjT[16];       // +0xC0 its transpose (the vertex-shader constants)
    D3DVIEWPORT8   viewport;            // +0x100 device viewport
    char           pad118[8];
    CMatrix        texMatrix;           // +0x120 texture-projection matrix (BuildTexProjMatrix)
    int            pos[3];              // +0x160 the render target camera's position (raw dwords)
    int            pad16C;
    int            field170;            // +0x170 render target field +0x84
};

// The render target description 0x40660 reads (also a CLightRig: GetShaderLighting runs on it).
struct SRtDesc
{
    char  pad0[0x50];
    float cam[4][4];                    // +0x50 camera matrix: right, up, at, position
};

#include "cg1/frustum.h"
#include "world/environment.h"

#include "game/racers.h"
#include "vehicle/vehiclesim.h"

// Copies the render target's +0x78/+0x7C pair to the manager and refreshes its view block. esc82: an
// inlined helper (every game caller, 0x135C7 / 0x3DA87 / 0x1AE7AB, stores +0x99C between `push gm` and
// the call, the +0x7C value in the target's register).
static __forceinline void RefreshViewBlock(CGraphicsManager *gm, char *target)
{
    *(int *)((char *)gm + 0x998) = *(int *)(target + 0x78);
    *(int *)((char *)gm + 0x99C) = *(int *)(target + 0x7C);
    UpdateViewBlock(gm, (char *)gm + 0x500);
}

// FUNCTION: 0x0003d9e0
// esc82: the RefreshViewBlock helper gives the +0x998/+0x99C stores; esc86: EDX = gm+0x500 before
// `push gm` is R9 (UpdateViewBlock declared (gm, block), not __fastcall(unused, block, gm)).
// Starts view `pass` (0 = full screen); for the full-screen pass the viewport is the screen minus
// the letterbox bars. Then records the active render target's size, resets the view origin and
// refreshes the shader constants.
void CGraphicsManager::RenderWater(int pass)
{
    char *self = (char *)this;
    BeginView(pass);
    if (pass == 0) {
        D3DVIEWPORT8 vp;
        vp.X = *(DWORD *)(self + 0x9B0);
        vp.Y = *(DWORD *)(self + 0x9B8);
        vp.Width = *(DWORD *)(self + 0x9A8);
        vp.Height = *(DWORD *)(self + 0x3C0) - *(DWORD *)(self + 0x9B8) * 2;
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        D3DDevice_SetViewport(&vp);
    }
    char *target = *(char **)(self + 0x3B0);
    int w = *(int *)(*(char **)(target + 0x58) + 0x68);
    *(int *)(self + 0x9A0) = w;
    int h = *(int *)(*(char **)(target + 0x58) + 0x6C);
    *(int *)(self + 0x9A4) = h;
    *(int *)(self + 0x990) = 0;
    *(int *)(self + 0x994) = 0;
    RefreshViewBlock(this, target);
}

#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80 (gamemodes/modec.h)
bool g_blurEffectsOn = false;           // 0x004A1D28 (q34x: its place in the block of explicit zeros is behind render_009.cpp's and in front of shadow.cpp's)

// The stage-state cache as this function's expansion has it: the list slot is written, then the count is
// re-read and bumped (the header's `list[n[stage]++][stage]` keeps the count in a register).
static __forceinline void CvStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    if (!g_rwXbStageStateDirty[type][stage]) {
        g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]][stage] = type;
        g_rwXbStageStateDirty[type][stage] = 1;
        g_rwXbStageStateNumDirty[stage]++;
    }
    g_rwXbStageState[type][stage] = value;
}

// The game calls D3DDevice_End 0x350320 out of line from CompositeView and RenderBloom only (its other users expand
// it). i8t: inline_depth(0) in a forceinline helper keeps the library's inline body a call here in the whole-program link.
#pragma inline_depth(0)
static __forceinline void EndOutOfLine() { D3DDevice_End(); }
#pragma inline_depth()
void __stdcall RestoreBackBuffer(CGraphicsManager *gm);

// FUNCTION: 0x0003da90 ?CompositeView@CGraphicsManager@@QAEXPBM@Z
// Notes: written from the disassembly incl. the 2P crash split (top half on even g_compositeParity, bottom half on odd).
// w12d 990 -> 0 (harness MATCH), in the order found: (1) the game's `if (split)` arm comes FIRST (the `!split` form put
// the full quad first and moved 429 rows: 990 -> 141); (2) the pixel constant is `cw` computed first, then c.x/y/z = 0 and
// c.w = cw (the zero stores sink to the call: 141 -> 109); (3) the first group of stage states uses CvStageState (list
// slot, then re-read count) but the second group, after End, the header's RwXbSetStageState (dirty flag, `list[n++]`)
// (109 -> 69), and the very first call (0, 0, 3) the header form too (69 -> 6); (4) `ih` before `texQ` in each arm moves the
// texQ store after the merge (6 -> 0). esc488: End 0x350320 is called out of line (harness D3D_END_OUTOFLINE); esc492: the
// SetVertexData2f mix (20 expanded: the whole non-split quad and every all-constant call of the split halves; 15 calls) is
// the LTCG inliner's per-site decision (plain `inline` stand-in plus -inlT55 in the water harness).
// Composites the view's off-screen scene (+0x890, stage 0) and its quarter-size copy (+0x8D8, stage 1)
// into the back buffer through the manager's shaders (+0x494 / +0x4A4), pixel constant 0 =
// (0, 0, 0, min(view[1] / 2, 1)). The two-player crash split draws one half of the screen per call
// (top half on even g_compositeParity, bottom half on odd); every other case draws one full quad.
// The stage/render states go through RenderWare's caches (RwXbSet*State) like the original.
void CGraphicsManager::CompositeView(const float *view)
{
    char *self = (char *)this;
    RestoreBackBuffer(this);
    bool split = (void *)g_session == (void *)&g_game.crashSetup2P && !g_752D80;
    g_rwXbStageTexture[0] = self + 0x890;
    RwXbSetStageState(0, 0, 3);
    CvStageState(0, 1, 3);
    CvStageState(1, 0, 3);
    CvStageState(1, 1, 3);
    RwXbSetRenderState(0x8F, 0);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetVertexShader(*(RwUInt32 *)(self + 0x494));
    RwXbSetPixelShader(*(RwUInt32 *)(self + 0x4A4));
    CVec4 c;                                // the aligned local behind the game's `and esp,-16` frame
    float cw = view[1] > 2.0f ? 1.0f : view[1] * 0.5f;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = cw;
    D3DDevice_SetPixelShaderConstant(0, &c, 1);
    g_rwXbStageTexture[0] = self + 0x890;
    g_rwXbStageTexture[1] = self + 0x8D8;
    int ih;
    float texH, texQ;
    if (split) {
        texH = 240.0f;
        ih = *(int *)(self + 0x3C0) / 2;
        texQ = 60.0f;
    } else {
        texH = 480.0f;
        ih = *(int *)(self + 0x3C0) - *(int *)(self + 0x9B8);
        texQ = 120.0f;
    }
    RwXbFlushRenderStates();
    D3DDevice_Begin(D3DPT_QUADLIST);
    static int g_compositeParity;           // 0x007547A0 (frame counter: which half the 2P crash split draws)
    if (split) {
        if (g_compositeParity % 2 == 0) {
            D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)*(int *)(self + 0x9B8));
            D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)*(int *)(self + 0x9B8));
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
        } else {
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)),
                                      (float)(*(int *)(self + 0x3C0) - *(int *)(self + 0x9B8)));
            D3DDevice_SetVertexData2f(9, 0.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)(*(int *)(self + 0x3C0) - *(int *)(self + 0x9B8)));
        }
        g_compositeParity++;
    } else {
        D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)*(int *)(self + 0x9B8));
        D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)*(int *)(self + 0x9B8));
        D3DDevice_SetVertexData2f(9, 640.0f, texH);
        D3DDevice_SetVertexData2f(10, 160.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
        D3DDevice_SetVertexData2f(9, 0.0f, texH);
        D3DDevice_SetVertexData2f(10, 0.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
    }
    EndOutOfLine();
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    g_rwXbStageTexture[1] = 0;
    RwXbSetRenderState(0x8F, 1);
    RwXbSetRenderState(0x93, 0x900);
}

// One vertex of the bloom passes' screen-covering triangles: four (or three) texture-coordinate sets
// (attributes 9..12) then the position (attribute 0), written by the original as inline
// D3DDevice_SetVertexData2f calls, all unrolled.
static __forceinline void BloomVert4(float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3,
                                     float x, float y)
{
    D3DDevice_SetVertexData2f(9, u0, v0);
    D3DDevice_SetVertexData2f(10, u1, v1);
    D3DDevice_SetVertexData2f(11, u2, v2);
    D3DDevice_SetVertexData2f(12, u3, v3);
    D3DDevice_SetVertexData2f(0, x, y);
}

static __forceinline void BloomVert3(float u0, float v0, float u1, float v1, float u2, float v2, float x, float y)
{
    D3DDevice_SetVertexData2f(9, u0, v0);
    D3DDevice_SetVertexData2f(10, u1, v1);
    D3DDevice_SetVertexData2f(11, u2, v2);
    D3DDevice_SetVertexData2f(0, x, y);
}

// The view rectangle scaled by `s` as the scissor of the pass.
// esc466: the game's `fstp [slot]; cvttss2si eax,[slot]` is an inline-asm truncation on a memory float
// (core/ftoi.h FloatToInt, esc83), not a cast (a cast calls _ftol2 on the x87 value).

// The game's frame is 16-aligned (`and esp,-16`) although RenderBloom's own locals are plain floats: a deleted 16-byte
// object in an inlined, call-free helper gives the frame without making it a 16-class caller of D3DDevice_SetRenderTargetFast
// (z in EBX).
static __forceinline void BloomAlignFrame() { CONV_ALIGN16_OBJ(); }

// x, y and z of a pixel-shader constant (w is left as it was: the game never writes it).
static __forceinline void BloomFill3(float *v, float s)
{
    v[0] = s;
    v[1] = s;
    v[2] = s;
}

static __forceinline void BloomRect(const CGraphicsManager *gm, float s, D3DRECT *r)
{
    int x1 = FloatToInt((float)gm->m_viewport[0] * s);
    r->x1 = x1;
    r->x2 = FloatToInt((float)gm->m_viewport[2] * s + x1);
    int y1 = FloatToInt((float)gm->m_viewport[1] * s);
    r->y1 = y1;
    r->y2 = FloatToInt((float)gm->m_viewport[3] * s + y1);
}

// FUNCTION: 0x0003e520 RenderBloom
// w4a: 623 -> 0. What decided it: (1) the harness stand-in for D3DDevice_SetRenderTargetFast 0x34CEF0 had the wrong
// convention (3 stack args; the game passes the surface on the stack and the depth surface, NULL, in EBX, ret 4);
// (2) RenderBloom's own locals are plain floats, not CVec4 (a 16-class local in the body moves that EBX parameter
// to the stack, R11), the aligned frame (`and esp,-16`) comes from BloomAlignFrame (a deleted 16-byte object in a
// call-free helper); (3) the three locals sit in ONE struct so the frame order is threshold 0x20, rect 0x30,
// constants 0x40 (declaration order of separate locals did not move them); (4) the constants are written as
// x, y, z only (w stays unwritten, as in the game) in ascending order; (5) BloomRect keeps x1/y1 in int locals
// (the game's fiadd reads the temp slot, not the rect); (6) the harness D3DDevice_Begin stores the push pointer
// before the state flags. Earlier (esc466/esc488): D3DDevice_End 0x350320 is called out of line (D3D_END_OUTOFLINE),
// and the four scissor float->int conversions are `fstp [slot]; cvttss2si eax,[slot]` (FloatToInt, inline asm).
// h8b: in the whole-program link (879) the first cause was D3DDevice_End, expanded at all three sites there and
// called in the game (i8t: EndOutOfLine fixes that). Relinks that left it expanded: the vertex and fill helpers
// as plain inlines (3319: the helpers become calls), the vertices as macros in this body (879), End behind an
// `if (gm)`, in a do-while(0) (879) or in a forceinline helper with a bool (1320).
// The view's bloom texture, in three screen passes of one big triangle each:
//   1. scene m_blurSurfaces[0] (+0x890) -> +0x8A8 (320x240): pixel shader +0x498 sums four taps each minus the
//      threshold c1 = 0.75 (a bright pass), vertex shader +0x48C, half-size scissor;
//   2. +0x8A8 -> +0x8C0: pixel shader +0x49C, vertical taps -2.83/-0.93/+0.93/+2.83 weighted c2..c5 =
//      0.18/0.42/0.42/0.18, quarter-size scissor;
//   3. +0x8C0 -> +0x8D8: vertex shader +0x490, pixel shader +0x4A0, horizontal taps -1.33/0/+1.33 weighted 0.4.
//      Unless `noTrail` it blends over the previous frame's bloom: ONE + CONSTANTALPHA, alpha = view[2] * 244.
// Composite 0x3DA90 adds +0x8D8 to the scene. Restores the scene render target.
void __stdcall RenderBloom(CGraphicsManager *gm, const float *view, unsigned char noTrail)
{
    struct {
        float threshold[4];
        D3DRECT r;
        float c[16];
    } k;
    BloomAlignFrame();
    BloomFill3(k.threshold, 0.75f);        // w is never set (the game passes it uninitialised)

    // pass 1: bright pass into +0x8A8
    BloomRect(&g_graphicsManager, 0.5f, &k.r);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[1], NULL);
    D3DDevice_SetScissors(1, FALSE, &k.r);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x93, 0);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 1);
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 4);
        RwXbSetStageState(s, 1, 4);
    }
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 29, 0);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm->m_blurSurfaces[0];
    RwXbSetVertexShader(gm->m_bloomVS_A);
    RwXbSetPixelShader(gm->m_bloomBrightPS);
    RwXbFlushRenderStates();
    D3DDevice_SetPixelShaderConstant(1, k.threshold, 1);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert4(-0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f);
    BloomVert4(2559.5f, -0.5f, 2560.5f, -0.5f, 2559.5f, 0.5f, 2560.5f, 0.5f, 1280.0f, 0.0f);
    BloomVert4(-0.5f, 1919.5f, 0.5f, 1919.5f, -0.5f, 1920.5f, 0.5f, 1920.5f, 0.0f, 960.0f);
    EndOutOfLine();

    // pass 2: vertical blur into +0x8C0
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[2], NULL);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 2);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm->m_blurSurfaces[1];
    RwXbSetPixelShader(gm->m_bloomBlurVPS);
    RwXbFlushRenderStates();
    BloomFill3(&k.c[0], 0.18f);
    BloomFill3(&k.c[4], 0.42000002f);
    BloomFill3(&k.c[8], 0.42000002f);
    BloomFill3(&k.c[12], 0.18f);
    BloomRect(&g_graphicsManager, 0.25f, &k.r);
    D3DDevice_SetScissors(1, FALSE, &k.r);
    D3DDevice_SetPixelShaderConstant(2, k.c, 4);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert4(0.0f, -2.8333333f, 0.0f, -0.9285714f, 0.0f, 0.9285714f, 0.0f, 2.8333333f, 0.0f, 0.0f);
    BloomVert4(1280.0f, -2.8333333f, 1280.0f, -0.9285714f, 1280.0f, 0.9285714f, 1280.0f, 2.8333333f, 640.0f, 0.0f);
    BloomVert4(0.0f, 957.16669f, 0.0f, 959.07141f, 0.0f, 960.92859f, 0.0f, 962.83331f, 0.0f, 480.0f);
    EndOutOfLine();

    // pass 3: horizontal blur into +0x8D8, blended over the previous frame's bloom
    RwXbSetVertexShader(gm->m_bloomVS_B);
    RwXbSetPixelShader(gm->m_bloomBlurHPS);
    D3DDevice_SetRenderTargetFast((D3DSurface *)gm->m_blurSurfaces[3], NULL, 0);
    D3DDevice_SetTexture(0, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    D3DDevice_SetTexture(1, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    D3DDevice_SetTexture(2, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    // matching (h1f): a named NULL: with the literal the library's SetTexture is expanded at this site
    D3DBaseTexture *noTexture = NULL;
    D3DDevice_SetTexture(3, noTexture);
    if (noTrail) {
        RwXbSetRenderState(0x3B, 0);
    } else {
        RwXbSetRenderState(0x3B, 1);
        RwXbSetRenderState(0x3E, 1);                    // SRCBLEND ONE
        RwXbSetRenderState(0x3F, 0x8003);               // DESTBLEND CONSTANTALPHA
        RwXbSetRenderState(0x4B, (RwUInt32)(int)(view[2] * 244.0f) << 24);
    }
    RwXbFlushRenderStates();
    BloomFill3(&k.c[0], 0.399996f);
    BloomFill3(&k.c[4], 0.399996f);
    BloomFill3(&k.c[8], 0.399996f);
    D3DDevice_SetPixelShaderConstant(2, k.c, 4);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert3(-1.3333334f, 0.0f, 0.0f, 0.0f, 1.3333334f, 0.0f, 0.0f, 0.0f);
    BloomVert3(638.66669f, 0.0f, 640.0f, 0.0f, 641.33331f, 0.0f, 640.0f, 0.0f);
    BloomVert3(-1.3333334f, 480.0f, 0.0f, 480.0f, 1.3333334f, 480.0f, 0.0f, 480.0f);
    EndOutOfLine();

    g_rwXbStageTexture[1] = 0;
    g_rwXbStageTexture[2] = 0;
    g_rwXbStageTexture[3] = 0;
    if (!noTrail) {
        RwXbSetRenderState(0x3E, 0x302);                // SRCALPHA
        RwXbSetRenderState(0x3F, 0x303);                // INVSRCALPHA
    }
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 1);
        RwXbSetStageState(s, 1, 1);
    }
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
}

static __forceinline void CopyViewBlock(const void *src, void *dst)
{
    *(SViewBlock *)dst = *(const SViewBlock *)src;
}
void BeginEffectPass();                                                 // 0x323D0 (render_004.cpp)
void EndEffectPass();                                                   // 0x324A0
void DrawEffectStrip(int mode);                                         // 0x32580
// esc65: the cube renderers below are aligned (and esp); called directly from them DrawEffectStrip lost its
// mode=EBX in the final link (esc57). A wrapper that holds no aligned object.
static __forceinline void CubeDrawEffectStrip(int mode) { DrawEffectStrip(mode); }

// The part of CGraphicsManager the cube renderers use (the view block, its saved copy and the cube probe).
struct SCubeView
{
    char            pad000[0x500];
    SViewConstBlock view;               // +0x500 the active view block
    CFrustumPlanes  planes;             // +0x680
    SViewConstBlock saved;              // +0x6E0 copy of the view block while the faces are drawn
    char            pad860[8];
    D3DSurface     *depth;              // +0x868 the back buffer's depth surface
    char            pad86C[0x890 - 0x86C];
    char            backBuffer[0x100];  // +0x890 D3DSurface header
    int             x, y, width, height;    // +0x990 the target rectangle
    float           scaleX, scaleY;     // +0x9A0
    char            pad9A8[0x9C4 - 0x9A8];
    int             dirty;              // +0x9C4 0x901 while a temporary view is set, 0x900 = restored
    char            pad9C8[8];
    D3DMATRIX       cubeProj;           // +0x9D0 the probe (SCubeProbe): its projection,
    D3DMATRIX       cubeView;           // +0xA10 the view of the current face
    CMatrix         cubeCamera;         // +0xA50 and its camera matrix
};
class CWorldStream;
void __stdcall RenderStreamCube(CWorldStream *stream);                  // 0x1ADA40 (debug/entitymgr.cpp; the harness stands it in)
void __stdcall SetScreenSpaceOffsetCall(float x, float y);              // 0x34E4E0 (D3DDevice_SetScreenSpaceOffset, called out of line here)

// p5x: an inline step: called directly from RenderEnvCube's aligned frame, RenderStreamCube pads its own frame in the whole-program link (0x18, the
// game 0x14) and 0x1ADD60 and CLightVolume::Setup 0x3A740 change with it (ltcg-matching.md "esc575").
static __forceinline void DrawViewStream(int view)
{
    RenderStreamCube((CWorldStream *)((char *)g_worldStreams + view * 0x1CC));
}
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out);
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// FUNCTION: 0x0003fa20 ?RenderEnvCube@@YGXPAVCGraphicsManager@@PBUCVec4@@H@Z
// matching (h1f, was 103): typed members, as RenderLobbyCube.
// The race version of RenderLobbyCube (0x3FEE0), called per view by EntityMgr_Prepare 0x1AE340 with
// pos = racer + 0x12B810. When g_raceState+0x0C/+0x10 (0x73A190/94) are both zero only the back-buffer
// target is restored. Otherwise it renders the six faces of the probe at gm+0x9D0 from `pos` raised by
// 0.5 (see RenderLobbyCube for the block layout); each face draws the view's world stream with the
// stream cube pass 0x1ADA40 (g_worldStreams[view], stride 0x1CC) instead of the three mesh lists.
// Here the screen-space offset is zeroed by an out-of-line call to 0x34E4E0 (the lobby inlines it).
void __stdcall RenderEnvCube(CGraphicsManager *gmObj, const CVec4 *pos, int view)
{
    SCubeView *gm = (SCubeView *)gmObj;
    const int *cubeFlags = (const int *)((char *)&g_raceState + 0x0C);   // 0x73A190 / 0x73A194
    if (!(cubeFlags[0] | cubeFlags[1])) {
        D3DDevice_SetRenderTarget((D3DSurface *)gm->backBuffer, gm->depth);
        return;
    }
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    SetScreenSpaceOffsetCall(0.0f, 0.0f);
    CopyViewBlock(&gm->view, &gm->saved);
    *(CVec4 *)gm->view.pos = *pos;
    ((CVec4 *)gm->view.pos)->y += 0.5f;
    D3DDevice_SetTransform(D3DTS_PROJECTION, &gm->cubeProj);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->view.proj);
    gm->x = 0;
    gm->y = 0;
    gm->width = 0x80;
    gm->height = 0x80;
    gm->scaleX = 1.0f;
    gm->scaleY = 1.0f;
    gm->dirty = 0x901;
    CVec2 window, offset;        // as RenderLobbyCube: window (stack) = 1, offset (EDX) = 0
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    for (int face = 0; face < 6; face++) {
        SetCubeFaceView((SCubeProbe *)&gm->cubeProj, (CVec4 *)gm->view.pos, face);
        *(D3DMATRIX *)gm->view.view = gm->cubeView;
        D3DDevice_SetTransform(D3DTS_VIEW, (D3DMATRIX *)gm->view.view);
        BuildFrustumPlanes(&gm->planes, gm->cubeCamera, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)gm->view.viewProj, (XGMATRIX *)gm->view.view, (XGMATRIX *)gm->view.proj);
        XGMatrixTranspose((XGMATRIX *)gm->view.viewProjT, (XGMATRIX *)gm->view.viewProj);
        BuildTexProjMatrix(&gm->cubeCamera, gmObj, &gm->view.texMatrix);
        D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
        DrawViewStream(view);
        if (g_environment.m_14C) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawEffectStrip(4);
            CubeDrawEffectStrip(5);
            EndEffectPass();
        }
        g_environment.SpawnFlareB();
    }
    gm->dirty = 0x900;
    D3DMATRIX *m = (D3DMATRIX *)gm->view.view;
    CopyViewBlock(&gm->saved, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->backBuffer, gm->depth);
}

// FUNCTION: 0x0003fe10 ??4SViewBlock@@QAEAAU0@ABU0@@Z
// The block's assignment operator: an out-of-line inline (COMDAT) copy in the game.
inline SViewBlock &SViewBlock::operator=(const SViewBlock &s)
{
    m0 = s.m0;
    m1 = s.m1;
    m2 = s.m2;
    m3 = s.m3;
    rec = s.rec;
    v0 = s.v0;
    v1 = s.v1;
    v2 = s.v2;
    v3 = s.v3;
    v4 = s.v4;
    last = s.last;
    return *this;
}
struct CMeshRenderer;
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (debug/entitymgr.cpp)
void __stdcall EntityMgr_DrawMeshLists(CMeshRenderer *renderer, int mode);   // 0x1AD350
typedef char CheckOff_SCubeView[offsetof(SCubeView, saved) == 0x6E0 && offsetof(SCubeView, x) == 0x990 &&
                                offsetof(SCubeView, cubeCamera) == 0xA50 ? 1 : -1];
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out);
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// FUNCTION: 0x0003fee0 ?RenderLobbyCube@@YGXPAVCGraphicsManager@@PBUCVec4@@@Z
// matching (h1f, was 91): the addresses are member expressions of a typed view, not one char* local each: the
// compiler's own hoisted temporaries give the game's stack slots, gm+0x580 twice included; only the restore at the
// end goes through a matrix pointer `m` (`add edx,0x40` for the projection). `dirty` is set right after the target
// rectangle. The harness links the real d3d8ltcg.lib (water.d3d.cpp) for the inlined Get/SetTransform.
// The lobby scene's environment cube map (called by 0x1AE6F0, the car-select/lobby 3D pass): renders
// the six faces of the cube probe at gm+0x9D0 from `pos` (a 16-byte aligned CVec4: the lobby car's
// position, or zero) raised by 0.5. The screen-space offset is zeroed for the faces; the view block
// gm+0x500..0x674 is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 =
// probe+0x40), the probe projection (gm+0x540 read back from the device), the frustum planes
// (gm+0x680), view*proj (gm+0x580, transposed to gm+0x5C0) and the texture-projection matrix
// (gm+0x620); Clear(0x83, black), the three mesh lists of g_meshRenderer, the sky strips 4/5 when
// g_environment.m_14C, and the flare. Then the view block, the device view/projection, the
// screen-space offset and the back-buffer target (gm+0x890/+0x868) are restored.
void __stdcall RenderLobbyCube(CGraphicsManager *gmObj, const CVec4 *pos)
{
    SCubeView *gm = (SCubeView *)gmObj;
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    D3DDevice_SetScreenSpaceOffset(0.0f, 0.0f);
    CopyViewBlock(&gm->view, &gm->saved);
    *(CVec4 *)gm->view.pos = *pos;
    ((CVec4 *)gm->view.pos)->y += 0.5f;
    D3DDevice_SetTransform(D3DTS_PROJECTION, &gm->cubeProj);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->view.proj);
    gm->x = 0;
    gm->y = 0;
    gm->width = 0x80;
    gm->height = 0x80;
    gm->scaleX = 1.0f;
    gm->scaleY = 1.0f;
    gm->dirty = 0x901;
    // BuildFrustumPlanes takes the stack vector (one here) as `window` and the register one (EDX, zero
    // here) as `offset`: the 90 degree cube-face frustum is the unit square at unit distance (esc677:
    // the names follow geometry.cpp's roles now; the values each register carries are unchanged).
    CVec2 window, offset;
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    for (int face = 0; face < 6; face++) {
        SetCubeFaceView((SCubeProbe *)&gm->cubeProj, (CVec4 *)gm->view.pos, face);
        *(D3DMATRIX *)gm->view.view = gm->cubeView;
        D3DDevice_SetTransform(D3DTS_VIEW, (D3DMATRIX *)gm->view.view);
        BuildFrustumPlanes(&gm->planes, gm->cubeCamera, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)gm->view.viewProj, (XGMATRIX *)gm->view.view, (XGMATRIX *)gm->view.proj);
        XGMatrixTranspose((XGMATRIX *)gm->view.viewProjT, (XGMATRIX *)gm->view.viewProj);
        BuildTexProjMatrix(&gm->cubeCamera, gmObj, &gm->view.texMatrix);
        D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 0);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 1);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 2);
        if (g_environment.m_14C) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawEffectStrip(4);
            CubeDrawEffectStrip(5);
            EndEffectPass();
        }
        g_environment.SpawnFlareB();
    }
    gm->dirty = 0x900;
    D3DMATRIX *m = (D3DMATRIX *)gm->view.view;      // view, then projection (as SetViewTransforms 0x405F0)
    CopyViewBlock(&gm->saved, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->backBuffer, gm->depth);
}

// FUNCTION: 0x000402c0
// Makes the back buffer the render target again, keeping the manager's depth buffer (the
// d3d8ltcg.lib getters/AddRef/Release are inlined here).
void __stdcall RestoreBackBuffer(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    D3DSurface *backBuffer = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget(backBuffer, *(D3DSurface **)((char *)gm + 0x868));
    D3DResource_Release(backBuffer);
}

// FUNCTION: 0x00040310 ?BuildTexProjMatrix@@YGXPBUCMatrix@@PAVCGraphicsManager@@PAU1@@Z
// esc666: the second column's half look axis is computed INTO c and then moved out of it as an __m128 (`h.v =
// c.v`): the game's `movaps xmm3,xmm5; mulps xmm3,xmm1; .. movaps xmm4,xmm3; movaps xmm3,[row1]` register copy,
// where c's register is reused for row1 * sy and h is added to it. A fresh `h = row2 * 0.5f` (any order, any
// Vec4Add operand order, +=) puts h straight into its own register with no copy (23-35). esc255: both divides
// first, `c = row0 * sx; c = Vec4Add(c, row2 * 0.5f)`, the translation stored straight into m.row[3].
// Builds the 3x4 texture-projection matrix of the water view from a camera matrix: the x and y
// columns are the camera's right/up axes scaled by -0.5/size plus half the look axis, the z
// column the look axis, and the translation row is dotted against them (centred on 0.5). The
// source is a matrix laid out as four rows; the output is assembled in a local and block-copied.
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out)
{
    CONV_STACK(gm);
    const float *size = (const float *)((const char *)gm + 0x9A0);
    float sx = -0.5f / size[0];
    float sy = -0.5f / size[1];
    CVec4 c = cam->row[0] * sx;
    c = Vec4Add(c, cam->row[2] * 0.5f);
    CMatrix m;
    m.row[0].x = c.x;
    m.row[1].x = c.y;
    m.row[2].x = c.z;
    m.row[3].x = 0.5f - (cam->row[3].Dot(c) + 0.5f);
    c = cam->row[2] * 0.5f;
    CVec4 h;
    h.v = c.v;
    c = cam->row[1] * sy;
    c = Vec4Add(c, h);
    m.row[0].y = c.x;
    m.row[1].y = c.y;
    m.row[2].y = c.z;
    m.row[3].y = 0.5f - (cam->row[3].Dot(c) + 0.5f);
    m.row[0].z = cam->row[2].x;
    m.row[1].z = cam->row[2].y;
    m.row[2].z = cam->row[2].z;
    m.row[3].z = 0.0f - cam->row[3].Dot(cam->row[2]);
    *out = m;
}

// FUNCTION: 0x00040500 ?ReflectView@CGraphicsManager@@QAEXM@Z
// Mirrors the view about the horizontal plane y = height (XGMatrixReflect, plane (0,1,0,-height))
// and pushes the new view-projection, transposed, as the vertex-shader constants.
void CGraphicsManager::ReflectView(float height)
{
    SWaterView *view = (SWaterView *)this;
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(m, view->saved);
    XGPLANE plane(0.0f, 1.0f, 0.0f, -height);
    XGMATRIX reflect;
    XGMatrixReflect(&reflect, &plane);
    XGMatrixMultiply((XGMATRIX *)m, &reflect, (XGMATRIX *)m);
    XGMatrixMultiply((XGMATRIX *)((char *)view + 0x580), (XGMATRIX *)m, (XGMATRIX *)view->proj);
    XGMatrixTranspose((XGMATRIX *)view->vsConst, (XGMATRIX *)((char *)view + 0x580));       // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, view->vsConst);
    view->dirty = 0x901;
}

// FUNCTION: 0x000405f0
// (0x3FE10 is SViewBlock's inline operator=, an out-of-line COMDAT copy: callers treat it as
// clobbering every scratch register, so the view pointer lives in EBP across the call.)
// Copies the saved camera block over the live one and pushes its view and projection transforms
// and shader constants to the device.
void __stdcall SetViewTransforms(SWaterView *view)
{
    CONV_STACK(view);
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(view->saved, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetVertexShaderConstant4(0x70, view->vsConst);
    view->dirty = 0x900;
}

// FUNCTION: 0x00040660 ?UpdateViewBlock@@YGXPAVCGraphicsManager@@PAX@Z
// (formerly not matching: esc272 matched it by storing field170 through an `int &` reference local. Older notes: only push esi is scheduled before the field170 store, game after; tried: cached vs reloaded desc pointer, pointer to cam rows, param order of 0x40310, p0..p2 temporaries, field170 first/after GetTransform, dev local, pos copy as loop (14 -> 6) int/unsigned/float/do-while, struct copy, desc local for cam loop, field170 as float copy / int local / between or after the GetTransforms / after Multiply, pos copy after the device reads, view/proj pointer locals (all same or worse); suspect: scheduler tie; esc156: a second driver site with the constant manager (the game's 0x135C7/0x1AE7AB `push 0x4D6170; mov edx, 0x4D6670`): unchanged; best score 6)
// Refreshes the view block of the manager from the active render target: its clip values, the
// device's view/projection matrices and viewport, their product (and its transpose, the shader
// constants), the texture-projection matrix of the camera, and the shader lighting of the rig.
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *blockArg)
{
    CONV_STACK(gm);
    SViewConstBlock *b = (SViewConstBlock *)blockArg;
    char *target = *(char **)((char *)gm + 0x3B0);
    char *rt = *(char **)(target + 0x58);
    const int *camPos = (const int *)(*(SRtDesc **)(rt + 4))->cam[3];
    for (int k = 0; k < 3; k++)
        b->pos[k] = camPos[k];
    // stored through a reference: the direct `b->field170 = ...` store schedules the `push esi` above
    // it, the game pushes after it (esc272)
    int &field170 = b->field170;
    field170 = *(int *)(rt + 0x84);
    D3DDevice_GetTransform(D3DTS_VIEW, (D3DMATRIX *)b->view);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)b->proj);
    D3DDevice_GetViewport(&b->viewport);
    XGMatrixMultiply((XGMATRIX *)b->viewProj, (XGMATRIX *)b->view, (XGMATRIX *)b->proj);
    XGMatrixTranspose((XGMATRIX *)b->viewProjT, (XGMATRIX *)b->viewProj);   // xgraphicsltcg.lib, inlined by LTCG
    CMatrix cam;
    const float (*src)[4] = (*(SRtDesc **)(rt + 4))->cam;
    for (int i = 0; i < 4; i++) {
        cam.row[i].x = src[i][0];
        cam.row[i].y = src[i][1];
        cam.row[i].z = src[i][2];
    }
    BuildTexProjMatrix(&cam, gm, &b->texMatrix);
    ((CLightRig *)rt)->GetShaderLighting((CShaderLighting *)((char *)gm + 0x680));
}

// The per-level swizzle: always on, but for tools/ltcgfull.py with B3_LTCGFULL_LIBCMT=0 (the link recipe up to
// ltcgfull_i16). That link lacks libcmt's __SEH_prolog / __SEH_epilog, and the XG calls crash it (m9l).
#if defined(B3_LINK_LIBCMT) || !defined(B3_WHOLE_PROGRAM)
#define WATER_SWIZZLE
#endif

// FUNCTION: 0x00040820 ?LoadWaterTextures@@ (MATCH, l3b 6 -> 0: a volatile read of the width in
// the loop's product, then a ternary with equal arms on the texture pointer. i2b: 556 with the old one-loop draft -> 6.
// Left then: the loop's byte count starts from bytes-per-pixel (`mov esi,eax; imul [w]; imul [h]`), the game's is
// width * bpp * height; no order, grouping, step or named operand moves it there (~40 forms), while the same product in
// the first copy follows the source's grouping. One bpp variable shared by both copies gives the game's kind of
// product but moves the frame slots (38). Tried and worse: one loop with `if (level)` 447, an inlined level helper 13 at
// best, a walking texture pointer 225, a reference to the slot 220.)
// Loads the water's textures: the "WaterFresnel" texture from the HUD dictionary, then the 17 bump
// maps Graphics/<n>.bum (128x128 V8U8, three mip levels). Each level is read from the file into the
// locked texture memory, then swizzled through a temporary linear copy. `out` receives the 18 textures.
bool __stdcall LoadWaterTextures(CTexture **out)
{
    CONV_STACK(out);                    // k1t: one call site, so the link passed it in EAX (the pin was only in a stand-in)
    *out = g_hudTextures->Find("WaterFresnel");
    for (int n = 0; n < 17; n++) {
        // matching: the texture pointer is read from its array slot at every use; the full-size level is written out
        // in front of the loop over the two smaller ones
        int width = 128;
        int height = 128;
        D3DLOCKED_RECT locked;
        char path[64];
        D3DSURFACE_DESC desc;
        _snprintf(path, 64, "Graphics/%d.bum", n);
        CFile *file = g_fileDevice->OpenFile(path, 1);
        // (through the out parameter; an assignment of CreateTexture2's result: 220)
        D3DDevice_CreateTexture(width, height, 3, 0, D3DFMT_V8U8, 0, &((D3DTexture **)out)[n + 1]);
        {
            D3DTexture_GetLevelDesc(((D3DTexture **)out)[n + 1], 0, &desc);
            D3DTexture_LockRect(((D3DTexture **)out)[n + 1], 0, &locked, NULL, 0);
            file->Read(locked.pBits, height * width * 2);
#ifdef WATER_SWIZZLE
            DWORD bpp = XGBytesPerPixelFromFormat(desc.Format);
            DWORD bytes = desc.Height * (bpp * desc.Width);
            void *linear = operator new(bytes);      // b3x: 0x40979 calls 0x243872 = operator new (malloc is 0x24419D)
            memcpy(linear, locked.pBits, bytes);
            XGSwizzleRect(linear, 0, NULL, locked.pBits, desc.Width, desc.Height, NULL, bpp);
            operator delete(linear);                 // 0x24386D (`jmp free`)
#endif
        }
        for (int level = 1; level < 3; level++) {
            height >>= 1;
            width >>= 1;
            // matching: two equal arms (the same slot either way): only the register of the texture pointer below changes
            D3DTexture_GetLevelDesc(file ? ((D3DTexture **)out)[n + 1] : ((D3DTexture **)out)[n + 1], level, &desc);
            D3DTexture_LockRect(((D3DTexture **)out)[n + 1], level, &locked, NULL, 0);
            file->Read(locked.pBits, height * width * 2);
#ifdef WATER_SWIZZLE
            DWORD bpp = XGBytesPerPixelFromFormat(desc.Format);
            // MATCH_VOLATILE: a volatile read of the width is what starts the product with it, not with bpp
            DWORD bytes = *(MATCH_VOLATILE DWORD *)&desc.Width * bpp * desc.Height;
            void *linear = operator new(bytes);
            memcpy(linear, locked.pBits, bytes);
            XGSwizzleRect(linear, 0, NULL, locked.pBits, desc.Width, desc.Height, NULL, bpp);
            operator delete(linear);
#endif
        }
        file->Close();
    }
    return true;
}

// FUNCTION: 0x00040ae0
// Inverts a rigid camera matrix in place: the rotation is transposed (inline asm: integer moves of
// the six off-diagonal elements) and the translation becomes the negated, transposed-rotated one.
// HAND-ASM: 0x40AFE reloads `lea edi,[esp+0x20]` right after the rep movsd that left EDI past the
// copy, and moves floats through EAX/ECX pairs; the compiler would reuse the copy's registers.
// esc519: `extern inline` (esc514): its callers spill XMM values across it (spillscan 3 of 40, 0 kept): a COMDAT.
extern inline void __stdcall NormaliseLook(CMatrix *m)
{
#if defined(_M_IX86)
    CMatrix t = *m;
    __asm {
        mov     esi, m
        lea     edi, t
        mov     eax, [edi + 0x10]
        mov     ecx, [edi + 0x20]
        mov     [esi + 4], eax
        mov     [esi + 8], ecx
        mov     eax, [edi + 4]
        mov     ecx, [edi + 0x24]
        mov     [esi + 0x10], eax
        mov     [esi + 0x18], ecx
        mov     eax, [edi + 8]
        mov     ecx, [edi + 0x18]
        mov     [esi + 0x20], eax
        mov     [esi + 0x24], ecx
        movss   xmm0, [esi + 0x30]
        movss   xmm1, [esi + 0x34]
        movss   xmm2, [esi + 0x38]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, [esi]
        mulps   xmm1, [esi + 0x10]
        mulps   xmm2, [esi + 0x20]
        addps   xmm0, xmm1
        addps   xmm0, xmm2
        movaps  [esi + 0x30], xmm0
    }
    m->row[3] = -m->row[3];
#else
    CMatrix t = *m;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            (&m->row[i].x)[j] = (&t.row[j].x)[i];
    CVec4 p = t.row[3];
    m->row[3].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m->row[0].v),
                                        _mm_mul_ps(_mm_set1_ps(p.y), m->row[1].v)),
                             _mm_mul_ps(_mm_set1_ps(p.z), m->row[2].v));
    m->row[3] = -m->row[3];
#endif
}

// FUNCTION: 0x00040b90
// h9b (20 -> 0): the 0xF0000000 of the locked pointer is the library's own work for D3DLOCK_TILED.
// Creates the 128x128 cube-map probe: its projection, the cube texture, a depth surface and the
// six face surfaces, each locked once and cleared (d3d8ltcg.lib's inlined CreateTexture2,
// GetCubeMapSurface2 and LockRect).
void __stdcall InitCubeProbe(SCubeProbe *probe)
{
    XGMatrixPerspectiveFovLH((XGMATRIX *)probe->proj, XG_PI / 2, 1.0f, krCubeProbeNear, krCubeProbeFar);
    D3DDevice_CreateCubeTexture(128, 1, 0, D3DFMT_A8R8G8B8, 0, &probe->cube);
    probe->depth = D3DDevice_CreateSurface2(128, 128, D3DUSAGE_DEPTHSTENCIL, D3DFMT_LIN_D24S8);
    for (int i = 0; i < 6; i++) {
        D3DLOCKED_RECT locked;
        D3DCubeTexture_GetCubeMapSurface(probe->cube, (D3DCUBEMAP_FACES)i, 0, &probe->faces[i]);
        D3DSurface_LockRect(probe->faces[i], &locked, NULL, D3DLOCK_TILED);
        memset(locked.pBits, 0, 0x8000);
    }
}

// Points the cube-map probe at one of its six faces: renders into that face's surface, then builds
// the face's camera matrix (right/up/look rows for +X,-X,+Y,-Y,+Z,-Z, translation = `pos`),
// stores it at +0x80 and its inverse (NormaliseLook) at +0x40.
// FUNCTION: 0x00040cf0 (NONMATCHING f4c: `.v =` (__m128) stores instead of CVec4::operator= for p / m.row[3] / the world rows, on the literal order and on this one: 14 (all `.v`, literal order), 19 or 9, none lower; esc658: the join block after the switch (the `ja` default lands on `mov edx,[pos]` in the game, on our hoisted `movaps xmm1,[m.row0]` in ours) holds the same instructions in another order, game `pos, p, m0, w0, m1, w1, m2, lea, w2, push, m3, w3`; the literal source order w0 w1 w2 m3 w3 gives `m0, pos, p, w0 .. lea, w2, m3, push, w3` (19): the m.row[0] load always goes to the top of the block and the m3 store never passes the push. Tried on the literal order and on the best one: w0-w2 (and w3) as `_mm_store_ps` (19; not a barrier here, esc445 does not apply; m3 first + four intrinsic stores 9), `p = *pos` after the three row copies (19+), `m.row[3] = *pos; world->row[3] = m.row[3]` (21), `world->row[3] = *pos; m.row[3] = world->row[3]` (26), two *pos reads (43), chained `w3 = m3 = *pos` (21) / `m3 = w3 = *pos` (53), `CVec4 p = *pos` copy-init (67), an `__m128 pv` (19), w3 before m3 (17), a `CMatrix *look = &m` used for the copies and the call (19), a `default: break;` / no break on case 5 (no change: 19 / 9). esc589 25 -> 9: 17 -> 9 from the permuter (--gen mix): the w stores through a `char *base = (char *)probe` copy taken after the memcpy (pop edi right after rep movsd, as in the game); 25 -> 17: m.row[3] = p stored BEFORE the world copy reads m.row[0..2]: a store into the local matrix orders the later loads of m below it, so *pos is loaded first as in the game (one aggregate = one memory object for the scheduler); left: our m.row[3] store stays right after the pos load (game: after push eax, just before world->row[3]) and pop edi after the w stores; orders m3 w3 w0 w1 w2 (26), w0 m3 .. (23), m3 w2 w1 w0 w3 (20), a whole `*world = m` copy (24); esc552 159 -> 25: rows stored straight into m in each case (the game's per-case movaps [m.row2]/[m.row1] + tail-merged case suffixes; with today's context r0/r1/r2 locals score 159, the direct form 54), the four w stores and the memcpy written through probe instead of a `view` pointer local (54 -> 27: gives probe=EBX, face=ESI, edi pushed late for rep movsd as in the game), world->row[3] stored before m.row[3] (27 -> 25); left: ours loads m.row[0] for the world copy before the pos load (the game loads *pos first) and pops edi after the w stores; older note: structure/ret 8 right, probe stays in ESI and face in EDI where the game has probe=EBX, face=ESI (+EDI for rep movsd), and our constants 0/1 are hoisted into xmm3/xmm4 where the game reloads xorps/movss per case path; tried: face/probe/pos param order, CONV_STACK on probe+pos, memcpy for the +0x40 copy, pos copied first via a CVec4 local, Axis3 by-value helper (worse: integer moves); esc425 218 -> 216: rows built into r0/r1/r2 and stored to m after the switch (the game keeps the first two rows in XMM2/XMM1 while v is rebuilt, as here); dropping the p local: no better (75 vs 71 diff lines); left: ours hoists 0/1 into XMM3/XMM4 for the whole function (game: xorps/movss per case and again after NormaliseLook, xmmclobber shows no clobber-set difference) and the game stores rows 2/1 inside each case before the jump to the shared tail)
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face)
{
    CONV_STACK_ASM(probe);              // t3: not CONV_STACK (address-taken in the link: 0x40CF0 matches there with ASM)
    CONV_STACK_ASM(pos);
    D3DDevice_SetRenderTarget(probe->faces[face], probe->depth);
    CMatrix m;
    CVec4 v;
    switch (face) {
    case 0:
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[0] = v;
        break;
    case 1:
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[0] = v;
        break;
    case 2:
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 3:
        v.x = 0.0f; v.y = -1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 4:
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 5:
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    }
    CVec4 p;
    p = *pos;
    m.row[3] = p;                       // matching: before the world copy (esc589, 25 -> 17)
    CMatrix *world = (CMatrix *)((char *)probe + 0x80);
    world->row[0] = m.row[0];
    world->row[1] = m.row[1];
    world->row[2] = m.row[2];
    world->row[3] = p;
    NormaliseLook(&m);
    // the w stores go through probe, not a `view` pointer local (that one costs a register: eax + edi);
    // matching: a byte-pointer copy of probe taken after the memcpy pops edi right after rep movsd (esc589)
    memcpy((char *)probe + 0x40, &m, sizeof(CMatrix));
    char *base = (char *)probe;
    ((CMatrix *)(base + 0x40))->row[0].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[1].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[2].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[3].w = 1.0f;
}

// FUNCTION: 0x00040F90
// Sets the render states and the four stages' first two texture-stage states of a screen-blur
// style pass (through the RenderWare Xbox driver's queues) and selects its vertex and pixel shader.
void SetWaterBlurPassStates()
{
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x40, 0);
    RwXbSetRenderState(0x8F, 0);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x4A, 0x8006);
    RwXbSetRenderState(0x3E, 1);
    RwXbSetRenderState(0x3F, 0);
    RwXbSetRenderState(0x41, 1);
    RwXbSetStageState(0, 0, 3);
    RwXbSetStageState(0, 1, 3);
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    RwXbSetStageState(2, 0, 3);
    RwXbSetStageState(2, 1, 3);
    RwXbSetStageState(3, 0, 3);
    RwXbSetStageState(3, 1, 3);
    RwXbSetVertexShader(0x444);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS);
}

// FUNCTION: 0x00041270
// Sets the render states of a plain textured pass, unbinds the four stage textures and makes the
// first two texture-stage states of every stage 1 (through the RenderWare Xbox driver's queues).
void SetPlainTexturedPassStates()
{
    RwXbSetRenderState(0x8F, 1);
    RwXbSetRenderState(0x93, 0x900);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x41, 0);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    g_rwXbStageTexture[2] = NULL;
    g_rwXbStageTexture[3] = NULL;
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    RwXbSetStageState(2, 0, 1);
    RwXbSetStageState(2, 1, 1);
    RwXbSetStageState(3, 0, 1);
    RwXbSetStageState(3, 1, 1);
}

// ---- 0x41480: the per-frame speed blur, pass A (promoted from the MVP draft in render_023.cpp, mvp_loop41) ----
// FeViewDrawPasses 0x42AD0 runs it on frames where BlurSetup gives no zoom blur (the race, every frame). The
// record is g_graphicsManager.m_currentView2 (0x4D6340 in the race): +0x00/+0x04 mask centre (0.5), +0x08/+0x0C mask size (~0.45),
// +0x10/+0x14 tap scale (0.985), +0x1C strength (1.0 in the race), +0x30 a byte that selects a one-quad variant
// (set in the race under cover, e.g. tunnels: mvp95 bug 18, where the missing variant left the target's lower half
// stale and FeViewPassB's one full quad shaded the lower half of the screen), +0x40 the mask texture.
// Two quads (top and bottom halves of the screen, split at the middle line), four taps shifted inward
// horizontally (and vertically at the outer edge): the picture is smeared towards the centre more the nearer a
// pixel is to the screen edge. The current target is sampled and drawn into gm+0x8A8 (320x240) with
// SetWaterBlurPassStates, PS gm+0x474 (average of the taps; c0..c2 as 0x461C0), diffuse = strength<<24 | 0xFFFFFF.
// Built everywhere since esc485 (was B3_MVP only: the draft took the record in ECX/ESI/EDI, not the game's EBX, and
// cost FeViewDrawPasses 0x42AD0 its MATCH).
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex               // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

// The speed-blur record (g_graphicsManager.m_currentView2) as FeViewPassA/B read it (CFeViewRecord is opaque in this TU).
struct SFeViewBlurRec
{
    float centreX, centreY;             // +0x00 mask centre (0.5)
    float sizeW, sizeH;                 // +0x08 mask size (~0.45)
    float tapX, tapY;                   // +0x10 tap scale (0.985)
    float pad18;                        // +0x18
    float strength;                     // +0x1C (1.0 in the race)
    char  pad20[0x10];                  // +0x20
    unsigned char oneQuad;              // +0x30 selects the one-quad variant
    char  pad31[0x0F];                  // +0x31
    void *mask;                         // +0x40 mask texture
};
typedef char CheckSize_SFeViewBlurRec_oneQuad[offsetof(SFeViewBlurRec, oneQuad) == 0x30 ? 1 : -1];
typedef char CheckSize_SFeViewBlurRec_mask[offsetof(SFeViewBlurRec, mask) == 0x40 ? 1 : -1];

static __forceinline void BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

// Tap k of one vertex.
static __forceinline void SetBlurTap(SScreenBlurVertex *v, int k, float u, float w)
{
    v->t[k][0] = u;
    v->t[k][1] = w;
}

// The vertex positions of FeViewPassA's quads over the w x h target (esc485: the game converts the int half sizes
// again in each arm, 0x416F7 / 0x41800 / 0x419AF / 0x41AAA).
static __forceinline void BlurOneQuadPos(SScreenBlurVertex *v, int w, int h, DWORD d)
{
    BlurVertex(&v[0], 0.0f, 0.0f, d);
    BlurVertex(&v[1], (float)w, 0.0f, d);
    BlurVertex(&v[2], (float)w, (float)h, d);
    BlurVertex(&v[3], 0.0f, (float)h, d);
}

static __forceinline void BlurTopQuadPos(SScreenBlurVertex *q, int w, int h, DWORD d)
{
    BlurVertex(&q[0], 0.0f, 0.0f, d);
    BlurVertex(&q[1], (float)w, 0.0f, d);
    BlurVertex(&q[2], (float)w, (float)h * 0.5f, d);
    BlurVertex(&q[3], 0.0f, (float)h * 0.5f, d);
}

static __forceinline void BlurBottomQuadPos(SScreenBlurVertex *q, int w, int h, DWORD d)
{
    BlurVertex(&q[0], 0.0f, (float)h * 0.5f, d);
    BlurVertex(&q[1], (float)w, (float)h * 0.5f, d);
    BlurVertex(&q[2], (float)w, (float)h, d);
    BlurVertex(&q[3], 0.0f, (float)h, d);
}

// TODO(merge): the viewport/screen fields at gm+0x4F8/0x4FC/0x604/0x60C are not named in graphicsmgr.h (padding).
static __forceinline int BlurGmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

// esc76: promotion tried and reverted (FeViewDrawPasses 0x42AD0 MATCH -> differs): compiled, this body takes the
// record in EDI (it was ECX in p-era tests), the game in EBX; entry registers follow the body's allocation (R3c),
// and this loop-form body is far from the game's (frame 0x21C vs 0x2D8, unrolled stores, w2/h2 in ESI/EDI, the
// record in EBX until the variant test after the draws). Needs the body written first. build/agent_esc76/showwater.txt.
// esc481 (body enabled alone, plain build: 940, FeViewDrawPasses 22): rec arrives in ESI (game EBX). The game keeps
// w2/h2 (ints) in ESI/EDI across _ftol2 (0x415CA, called AFTER the float set-up, not first) and converts them again
// in each branch (cvtsi2ss from EDI/ESI at 0x416F7, 0x41800, 0x419AF, 0x41AAA): the one-quad and two-quad builds are
// if/else arms (je 0x41856 at 0x415DD, the one-quad arm jumps to the shared tail 0x41D2D), not an `if` followed by
// an unconditional two-quad build as here. Tried: alpha after the float set-up + hw/hh converted per use + if/else
// (917/920, rec still ESI: our build CSEs the first (float)w2 into a stack slot).
// esc485 (fixed, body built everywhere): written unrolled from the disassembly as two if/else arms. The half sizes
// are re-read as `BlurGmInt(0x4F8) / 2` in each arm (int-taking forceinline position helpers, each conversion
// written at its use): VC's float CSE then sees different int expressions and converts again per arm, and the
// later int CSE keeps the loads in ESI/EDI across _ftol2, as the game does; rec arrives in EBX. With named int
// locals w2/h2 the first (float)w2 is CSE'd into a stack slot (rec in ESI/EDI). CONV_ALIGN_NEED keeps
// FeViewDrawPasses 0x42AD0's alignment pad (push ecx) that the old stand-in's ALIGN_NEED gave.

// FUNCTION: 0x00041480 FeViewPassA (MATCH, m2b 9 -> 0: the three quad blocks are one struct, one frame object fewer; that number decides the slot order of scalars with equal reference counts. Older: m1b: one variable for both arms (lx0, rx0, w, h, a tap value) 9, p[] as three scalars 31. l1t 9,10 more forms: rx0 written as dx + x1 53, x1 or o1 behind a volatile store 176 / 50, copies 9. l1b 31 -> 9: the three y tap offsets are one array, `float p[3]`, indexed directly (their slots 0x34 / 0x38 / 0x3C are neighbours; reference names for the elements give 358). Left: only the slots of x1 (game 0x2C) and o1 (0x30) are exchanged; about 45 forms (tap values as locals, o / x arrays, a struct {o1, p1..p3} 20, declaration order, zero variables) do not move them. Every value stored in the vertices is the game's. h14b 455 -> 375: the half sizes as int locals of each arm, every quad's taps before its positions, the screen width converted at each use (~2,000 climber builds). Older: h10b 555 -> 455: `x *= k` on named locals (o1, p1, shift) instead of one product, the screen width read once, and the pair stores in an order found by a climb (~840 builds). That order is not the game's store order, which the 555 form had. Older: w52h 577 -> 574: p2 computed right after p1 (the game stores p1, o1, p2, o3 / p3, o2 in that order); the rest is the game's constant pre-loads (3.0 in XMM2 and 2.0 in XMM4 at entry, ours loads them at first use) and the SSE schedule; w49a 689 -> 577 (insns 437 of 444): (1) the source surface is the BACK BUFFER, `D3DDevice_GetBackBuffer2(0)` (device +0x1A14, no null test, AddRef count kept in EDI), not GetRenderTarget2 (+0x1A04 with a test; 689 -> 600 was the next item, this one 600 -> 577); (2) the tail `D3DResource_Release(src)` is EXPANDED in the game (0x41E6D-0x41EB1: head of the 0x34C8A0 body, its recursive call 0x41E90 and the destroy call 0x34C750 stay calls) while RestoreBackBuffer 0x402C0 calls 0x34C8A0: the harness stand-in (harness/render/water.d3d.cpp) is now a plain `inline` body with PIN_FUNC (an `inline`/`__forceinline` body nobody calls in its own TU is never emitted -> the caller's call stayed unresolved) whose recursion and destroy go through separately pinned opaque callees (a recursive body is not inlined); the 23 missing instructions came back, 0 lost in the TU. Earlier: g12: the whole-program link had rec on the stack (harness: EBX) because of an address-take edge, not this body: CB3SatNavComponent::Func_DDCF0 0xDDCF0 took FeEndView 0xFAC70's address in its own aligned body; with the take in a forceinline helper (C_vt_003AB4D0.cpp FeSetEndViewDraw) rec is EBX and FeViewDrawPasses 0x42AD0 matches there; w18c 785 -> 689: the game stores each distinct tap value to the two vertices that share it back to back (rx0 to v1+v2, lx0+o1 to v0+v3, y0+p1 to v0+v1, ...), in a fixed value order and with the vertex positions between the groups (one-quad arm: positions after the x-groups; two-quad arm: top-quad positions after its taps, bottom quad's after its taps), so the taps are BlurTapPair calls in the game's order (decoded from the store addresses: build/agent_w18c/decode.py); esc485 785: conv SAME (rec=EBX); left: SSE schedule/slots of the tap set-up, the prologue loads (the game loads 0.5 and the tap scale first))
// The per-frame speed blur, pass A: one quad (the +0x30 byte) or two (top/bottom halves), taps shifted inward. The
// game inlines GetBackBuffer2 / the render-target switch (AddRef 0x34C860, SetRenderTarget 0x34CBF0) and the head
// of Release 0x34C8A0.
void FeViewPassA(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // the game's frame is `and esp,-16` (deleted aligned object)
    CONV_ALIGN_NEED();                  // FeViewDrawPasses 0x42AD0 pads for this callee (push ecx, R7b)
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    char *gm = (char *)&g_graphicsManager;
    // Tap k lies o<k> / p[k - 1] texels inside the edge. p0 is a variable on purpose: folded late, it gives the copies of
    // y0 and y1 the game makes for tap 0 (0x41868, 0x41B16).
    float p0 = 0.0f;
    float p[3];                                     // one array: the game's three neighbouring slots 0x34..0x3C
    float o1 = rec->tapX;
    o1 *= 3.0f;
    p[0] = (float)(BlurGmInt(0x4FC) / 2) / (float)(BlurGmInt(0x4F8) / 2) * rec->tapY;
    p[0] *= 3.0f;
    float o2 = o1 * 2.0f;
    p[1] = p[0] * 2.0f;
    float o3 = o1 * 3.0f;
    p[2] = o1 * 3.0f;                               // the game's y taps use tapX * 9 too (own slot, 0x4150C)
    float x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    float x0 = (float)g_graphicsManager.m_safeAreaLeft;
    float top = (float)g_graphicsManager.m_safeAreaTop;
    float y0 = (float)(DWORD)BlurGmInt(0x604) + top;
    float y1 = (float)(DWORD)BlurGmInt(0x60C) - top;
    float ymid = (y1 - y0) * 0.5f + top;
    float shift = (float)g_graphicsManager.m_displayWidth * 0.5f - (float)g_graphicsManager.m_displayWidth * rec->centreX;
    shift *= 0.05f;
    float dx = 0.0f - shift;
    DWORD a = (DWORD)(int)(rec->strength * 255.0f) << 24;   // _ftol2 after the float set-up (0x415CA)
    // One frame object for the one-quad block and the two-quad blocks: the number of aggregate locals decides how VC orders
    // the slots of equally often used scalars (three arrays or two exchange the slots of x1 and o1).
    struct { SScreenBlurVertex one[4], qa[4], qb[4]; } quads;
    SScreenBlurVertex (&one)[4] = quads.one, (&qa)[4] = quads.qa, (&qb)[4] = quads.qb;
    if (rec->oneQuad) {
        // One-quad variant (0x415E3..0x41851): one quad over the whole target, top taps / bottom taps,
        // diffuse alpha only (the game stores alpha << 24 without the 0xFFFFFF here).
        float lx0 = dx + x0, rx0 = dx + x1;
        int w = BlurGmInt(0x4F8) / 2, h = BlurGmInt(0x4FC) / 2;
        SetBlurTap(&one[0], 0, lx0, y0 + p0);
        SetBlurTap(&one[1], 0, rx0, y0 + p0);
        SetBlurTap(&one[2], 0, rx0, y1 - p0);
        SetBlurTap(&one[3], 0, lx0, y1 - p0);
        SetBlurTap(&one[0], 1, x0 + o1 + dx, y0 + p[0]);
        SetBlurTap(&one[1], 1, x1 - o1 + dx, y0 + p[0]);
        SetBlurTap(&one[2], 1, x1 - o1 + dx, y1 - p[0]);
        SetBlurTap(&one[3], 1, x0 + o1 + dx, y1 - p[0]);
        SetBlurTap(&one[0], 2, x0 + o2 + dx, y0 + p[1]);
        SetBlurTap(&one[1], 2, x1 - o2 + dx, y0 + p[1]);
        SetBlurTap(&one[2], 2, x1 - o2 + dx, y1 - p[1]);
        SetBlurTap(&one[3], 2, x0 + o2 + dx, y1 - p[1]);
        SetBlurTap(&one[0], 3, x0 + o3 + dx, y0 + p[2]);
        SetBlurTap(&one[1], 3, x1 - o3 + dx, y0 + p[2]);
        SetBlurTap(&one[2], 3, x1 - o3 + dx, y1 - p[2]);
        SetBlurTap(&one[3], 3, x0 + o3 + dx, y1 - p[2]);
        BlurOneQuadPos(one, w, h, a);
    } else {
        // Two quads (0x41856..0x41D26): top and bottom halves, split at the middle line.
        DWORD d = a | 0xFFFFFF;
        float lx0 = dx + x0, rx0 = dx + x1;
        int w = BlurGmInt(0x4F8) / 2, h = BlurGmInt(0x4FC) / 2;
        SetBlurTap(&qa[0], 0, lx0, y0 + p0);
        SetBlurTap(&qa[1], 0, rx0, y0 + p0);
        SetBlurTap(&qa[2], 0, rx0, ymid);
        SetBlurTap(&qa[3], 0, lx0, ymid);
        SetBlurTap(&qa[0], 1, x0 + o1 + dx, y0 + p[0]);
        SetBlurTap(&qa[1], 1, x1 - o1 + dx, y0 + p[0]);
        SetBlurTap(&qa[2], 1, x1 - o1 + dx, ymid);
        SetBlurTap(&qa[3], 1, x0 + o1 + dx, ymid);
        SetBlurTap(&qa[0], 2, x0 + o2 + dx, y0 + p[1]);
        SetBlurTap(&qa[1], 2, x1 - o2 + dx, y0 + p[1]);
        SetBlurTap(&qa[2], 2, x1 - o2 + dx, ymid);
        SetBlurTap(&qa[3], 2, x0 + o2 + dx, ymid);
        SetBlurTap(&qa[0], 3, x0 + o3 + dx, y0 + p[2]);
        SetBlurTap(&qa[1], 3, x1 - o3 + dx, y0 + p[2]);
        SetBlurTap(&qa[2], 3, x1 - o3 + dx, ymid);
        SetBlurTap(&qa[3], 3, x0 + o3 + dx, ymid);
        BlurTopQuadPos(qa, w, h, d);
        SetBlurTap(&qb[0], 0, lx0, ymid);
        SetBlurTap(&qb[1], 0, rx0, ymid);
        SetBlurTap(&qb[2], 0, rx0, y1 - p0);
        SetBlurTap(&qb[3], 0, lx0, y1 - p0);
        SetBlurTap(&qb[0], 1, x0 + o1 + dx, ymid);
        SetBlurTap(&qb[1], 1, x1 - o1 + dx, ymid);
        SetBlurTap(&qb[2], 1, x1 - o1 + dx, y1 - p[0]);
        SetBlurTap(&qb[3], 1, x0 + o1 + dx, y1 - p[0]);
        SetBlurTap(&qb[0], 2, x0 + o2 + dx, ymid);
        SetBlurTap(&qb[1], 2, x1 - o2 + dx, ymid);
        SetBlurTap(&qb[2], 2, x1 - o2 + dx, y1 - p[1]);
        SetBlurTap(&qb[3], 2, x0 + o2 + dx, y1 - p[1]);
        SetBlurTap(&qb[0], 3, x0 + o3 + dx, ymid);
        SetBlurTap(&qb[1], 3, x1 - o3 + dx, ymid);
        SetBlurTap(&qb[2], 3, x1 - o3 + dx, y1 - p[2]);
        SetBlurTap(&qb[3], 3, x0 + o3 + dx, y1 - p[2]);
        BlurBottomQuadPos(qb, w, h, d);
    }
    SetWaterBlurPassStates();
    float c[3][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.66f },
                      { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    D3DDevice_SetPixelShaderConstant(2, c[2], 1);
    D3DSurface *src = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    if (rec->oneQuad) {                 // the game tests the variant byte again here (record kept in EBX)
        RwXbDrawWithState(8, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(8, 4, (int)qa, sizeof(SScreenBlurVertex));
        RwXbDrawWithState(8, 4, (int)qb, sizeof(SScreenBlurVertex));
    }
    D3DResource_Release(src);
}

// The three blur taps of one FeViewPassB vertex.
static __forceinline void SetBlurTaps(SScreenBlurVertex *v, float u0, float v0, float u1, float v1, float u2, float v2)
{
    v->t[0][0] = u0; v->t[0][1] = v0;
    v->t[1][0] = u1; v->t[1][1] = v1;
    v->t[2][0] = u2; v->t[2][1] = v2;
}

// FUNCTION: 0x00041ec0 FeViewPassB (MATCH, m2b 62 -> 0: q[2][4] split into qa[4] and qb[4], one frame object more; that number decides the slot order of scalars with equal reference counts. Older: m1b 79 -> 62: iu, u0 and x1 one variable each for both arms; every instruction and every
// slot's set of values now agree, only the order of the slots is left (game: iu, x1, tap, q2, tap, u0, h3, h2, mv, q1, bottom; ours u0, q2, tap, x1,
// tap, iu, q1, h3, bottom, h2, mv). Declaration order, names and zero terms don't move it, a further variable does
// (u1 per arm 114, tap locals 175-259). l1b: 79 holds; arrays or structs for ymid / vpH / hm, bottom / hw, q, h: 287-299 (they share slots with temporaries in the game), u1 as a local 149, ymid / hm later 347 / 552. Left: slot order, iu stored one row late; every value stored in the vertices is the game's. h11b 815 -> 636: the game fills the quads vertex by vertex, each value written as an expression at its vertex (the safe-area conversions are done again for the fourth vertex, `hh - q` at the third), only y0, iu / iv and the mask corners are locals; the shift is multiplied by 0.05 in its own statement. BEHAVIOUR: the one-quad variant's top mask coordinate is 0.5 - centreY / mv (0x4209D, stored at 0x421F4 / 0x42216), not 0.5 as in the two-quad variant; this source wrote 0.5, so the upper half of the mask was missing there. Left: the game copies q1 (and q2 in the second arm) to a slot of its own and keeps w2 in EDI from the start; ~400 climber builds, a quad helper taking the corners is worse (836). w48c 815 re-measured, no source change: conv lines agree (record ESI; RwXbDrawWithState stand-in is `no ret (noreturn?)` against the game's 0x1f-byte caller-pop body: SAME verdict); register-blind skeleton diff 309 (game 503 insns, ours 494: the game's one-quad path and two-quad path each recompute the safe-area cvtsi2ss loads and 1/mu, 1/mv; the diff is the SSE schedule of the tap set-up, ~190 moved rows); not tried before: none of the helper forms (BlurShiftX / BlurAspectTap are forceinline statics, nothing x87 left to swap for Abs-like helpers); w12d 858 -> 825 (494 of the game's 503 instructions): dx and q1 convert the half sizes per use from re-reads of the graphics manager ints, not from named ints / named floats (845, then 825 with the re-read; the int value is CSE'd across _ftol2 but the float conversion is not in the game, ours still reloads hw from its spill slot where the game does `cvtsi2ss xmm4,edi` from EDI = w2 kept across the call); tried without gain: named w2/h2 ints, hh per use (879/883), hw+hh+hm per use (914), hw/hh/hm in a local struct (837), x1/y1 moved after the lx/rx set (829-837), vertex positions after the taps (827-838); w4a: 877 -> 858 and 440 -> 500 of the game's 503 instructions: the game computes the vertex geometry (x0/y0/x1/y1, u0/u1/vB, lx*/rx*) separately inside each of the one-quad and two-quad branches (the two-quad path redoes the safe-area loads, 1/mu, 1/mv, K), only dx, q*, h* and hw/hh/hm are common before the test; the rest is the SSE schedule/spill order; esc466: g_graphicsManager.m_displayWidth/g_safeArea* were undefined in the harness (unresaudit), now defined in harness/render/water.safearea.cpp: no score change, 877; the game computes dx (`0 - (w*0.5 - w*cx) * tapX * 0.05`) and q1..q3/h1..h3 before the oneQuad test and stores (float)w2 at [esp+0x5c] it never seems to read back in the one-quad path)
// Structure agrees (frame 0x2d8 vs the game's 0x2ec, three separate vertex blocks, locals c0/c1 for the pixel-shader
// constants, hw converted from the int at each use), but the SSE schedule of the tap set-up differs throughout
// (score 914, ~490 diff lines): the game computes the tap coordinates in a different order and spills 0x14 more.
// tried: hw as a local vs (float)w2 per use, bool oneQuad vs reading the byte per test, static const c[2][4] vs
// local c0/c1, one vs separate vertex blocks. FeViewDrawPasses 0x42AD0 keeps matching with this body.
// Second pass of the speed blur (record in ESI): the 320x240 target gm+0x8A8 drawn back over the screen with
// SRCALPHA / INVSRCALPHA, PS gm+0x478 (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps
// 6/12/18 x tapX texels plus the D3D half-texel constant 0.53125, stage 3 = the mask in normalised coordinates.
// One quad when the +0x30 byte is set, otherwise two (top and bottom halves split at the middle line).
void FeViewPassB(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // the game's frame is `and esp,-16` (deleted aligned object)
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    int w2 = BlurGmInt(0x4F8) / 2, h2i = BlurGmInt(0x4FC) / 2;
    float hw = (float)(BlurGmInt(0x4F8) / 2);
    float hh = (float)(BlurGmInt(0x4FC) / 2);
    // The tap rectangle: left / top are variables on purpose, folded late they give the copies the game makes of
    // q1, q2, hh and iu (0x420C3, 0x42444, 0x41F04, 0x42076).
    float left = 0.0f, top = 0.0f;
    float bottom = top + hh;
    float hm = bottom * 0.5f;
    float vpH = (float)(DWORD)BlurGmInt(0x60C);
    float vpY = (float)(DWORD)BlurGmInt(0x604);
    float ymid = vpH * 0.5f + vpY;
    float mu = rec->sizeW * 2.5f;
    float mv = rec->sizeH * 2.5f;
    DWORD diffuse = (DWORD)(int)(rec->strength * 255.0f) << 24;
    float shift = ((float)w2 * 0.5f - (float)w2 * rec->centreX) * rec->tapX;
    shift *= 0.05f;
    float dx = 0.0f - shift;
    float h1 = rec->tapX * 6.0f;
    float q1 = (float)h2i / (float)w2 * rec->tapX * 6.0f;
    float h2 = h1 * 2.0f;
    float q2 = q1 * 2.0f;
    float h3 = h1 * 3.0f;
    float q3 = q1 * 3.0f;
    // Three separate frame objects: with one q[2][4] the scalars used equally often get their slots in another order.
    SScreenBlurVertex one[4];
    SScreenBlurVertex qa[4], qb[4];         // top half, bottom half
    const float K = 0.53125f;               // D3D constant 0x35BEE0
    // One variable each for both arms: every value then shares its stack slot with the same other values as in the game (m1b).
    float iu, u0, x1;
    if (rec->oneQuad) {
        // Every vertex: position, mask coordinate, then the three taps.
        BlurVertex(&one[0], (float)g_graphicsManager.m_safeAreaLeft, (float)g_graphicsManager.m_safeAreaTop + vpY, diffuse);
        iu = 1.0f / mu;
        u0 = 0.5f - (left + iu) * rec->centreX;
        float iv = 1.0f / mv;
        float vT = 0.5f - rec->centreY * iv;
        SetBlurTap(&one[0], 3, u0, vT);
        SetBlurTaps(&one[0], h1 + dx + K, top + q1, h2 + dx + K, top + q2, h3 + dx + K, top + q3);
        x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
        BlurVertex(&one[1], x1, (float)g_graphicsManager.m_safeAreaTop + vpY, diffuse);
        SetBlurTap(&one[1], 3, u0 + iu, vT);
        SetBlurTaps(&one[1], hw - h1 + dx + K, top + q1, hw - h2 + dx + K, top + q2, hw - h3 + dx + K, top + q3);
        float vB = vT + iv;
        BlurVertex(&one[2], x1, vpH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&one[2], 3, u0 + iu, vB);
        SetBlurTaps(&one[2], hw - h1 + dx + K, bottom - q1, hw - h2 + dx + K, bottom - q2, hw - h3 + dx + K, bottom - q3);
        BlurVertex(&one[3], (float)g_graphicsManager.m_safeAreaLeft, vpH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&one[3], 3, u0, vB);
        SetBlurTaps(&one[3], h1 + dx + K, bottom - q1, h2 + dx + K, bottom - q2, h3 + dx + K, bottom - q3);
    } else {
        BlurVertex(&qa[0], (float)g_graphicsManager.m_safeAreaLeft, (float)g_graphicsManager.m_safeAreaTop + vpY, diffuse);
        iu = 1.0f / mu;
        u0 = 0.5f - (left + iu) * rec->centreX;
        SetBlurTap(&qa[0], 3, u0, 0.5f);
        SetBlurTaps(&qa[0], h1 + dx + K, top + q1, h2 + dx + K, top + q2, h3 + dx + K, top + q3);
        x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
        BlurVertex(&qa[1], x1, (float)g_graphicsManager.m_safeAreaTop + vpY, diffuse);
        SetBlurTap(&qa[1], 3, u0 + iu, 0.5f);
        SetBlurTaps(&qa[1], hw - h1 + dx + K, top + q1, hw - h2 + dx + K, top + q2, hw - h3 + dx + K, top + q3);
        BlurVertex(&qa[2], x1, ymid, diffuse);
        SetBlurTap(&qa[2], 3, u0 + iu, 0.5f);
        SetBlurTaps(&qa[2], hw - h1 + dx + K, hm, hw - h2 + dx + K, hm, hw - h3 + dx + K, hm);
        BlurVertex(&qa[3], (float)g_graphicsManager.m_safeAreaLeft, ymid, diffuse);
        SetBlurTap(&qa[3], 3, u0, 0.5f);
        SetBlurTaps(&qa[3], h1 + dx + K, hm, h2 + dx + K, hm, h3 + dx + K, hm);
        BlurVertex(&qb[0], (float)g_graphicsManager.m_safeAreaLeft, ymid, diffuse);
        SetBlurTap(&qb[0], 3, u0, 0.5f);
        SetBlurTaps(&qb[0], h1 + dx + K, hm, h2 + dx + K, hm, h3 + dx + K, hm);
        BlurVertex(&qb[1], x1, ymid, diffuse);
        SetBlurTap(&qb[1], 3, u0 + iu, 0.5f);
        SetBlurTaps(&qb[1], hw - h1 + dx + K, hm, hw - h2 + dx + K, hm, hw - h3 + dx + K, hm);
        BlurVertex(&qb[2], x1, vpH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        qb[2].t[3][0] = u0 + iu;                  // the game works out the v terms after this store (0x4283B)
        float iv = 1.0f / mv;
        float vT = 0.5f - rec->centreY * iv;
        float vB = vT + iv;
        qb[2].t[3][1] = vB;
        SetBlurTaps(&qb[2], hw - h1 + dx + K, bottom - q1, hw - h2 + dx + K, bottom - q2, hw - h3 + dx + K, bottom - q3);
        BlurVertex(&qb[3], (float)g_graphicsManager.m_safeAreaLeft, vpH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&qb[3], 3, u0, vB);
        SetBlurTaps(&qb[3], h1 + dx + K, bottom - q1, h2 + dx + K, bottom - q2, h3 + dx + K, bottom - q3);
    }
    RwXbSetRenderState(0x3B, 1);                    // ALPHABLENDENABLE
    RwXbSetRenderState(0x3E, 0x302);                // SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);                // INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    float c1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    g_rwXbStageTexture[0] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[1] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[2] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[3] = rec->mask;
    if (rec->oneQuad) {
        RwXbDrawWithState(8, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(8, 4, (int)qa, sizeof(SScreenBlurVertex));
        RwXbDrawWithState(8, 4, (int)qb, sizeof(SScreenBlurVertex));
    }
    SetPlainTexturedPassStates();
}

// FUNCTION: 0x00042ad0 FeViewDrawPasses
// (esc5: the dead push ecx/pop ecx is the R7b alignment pad: both passes need an 8-aligned stack and the caller
// 0x1AE340 provides one; harness: ALIGN_NEED() in the pass stand-ins, ALIGN_PROVIDER() in the calling helper)
// Runs the front-end view's two 3D passes, unless the extra passes are off or this is the
// two-player crash set-up.
void FeViewDrawPasses(CFeViewRecord *rec)
{
    if (g_graphicsManager.m_feViewPasses && (void *)g_session != (void *)&g_game.crashSetup2P) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
}

#if 0  // superseded by RenderEnvCube above (kept for the record of the MVP draft's notes)
// ---- 0x3FA20 the environment cube map (MVP draft from the disassembly, mvp_loop26; NONMATCHING, not a harness target) ----
// When g_raceState+0x0C/+0x10 (0x73A190/94) are non-zero (every race frame in the original), renders the six
// faces of the cube probe at gm+0x9D0 from `pos` (racer+0x12B810) raised by 0.5: the view block gm+0x500..0x674
// is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 = probe+0x40), the probe
// projection (gm+0x540 copied from the device), the frustum planes (gm+0x680), view*proj (gm+0x580, transposed
// to gm+0x5C0) and the texture-projection matrix (gm+0x620); Clear(0x83, black), the stream's cube pass
// (0x1ADA40), the sky strips 4/5 when g_environment+0x14C, and the flare. Then the view block, the device
// view/projection and the back-buffer target (gm+0x890/+0x868) are restored. The car body shader reflects this
// cube; with only the restore (rounds 17-25) the cube stayed black and the player car read near-black.
// Not drafted: the screen-space offset save/zero/restore around the faces (dev+0xEF8/0xEFC).
struct CRaceState;
class CB3World;
extern CB3World g_world;                                          // 0x0060EA00 (app/racetask.h)

// The six cube faces of 0x3FA20 (race: `stream` is the world stream, drawn by 0x1ADA40). The lobby
// version 0x3FEE0 is RenderLobbyCube above.
static void Mvp_CubeFaces(CGraphicsManager *gmObj, void *pos, void *stream)
{
    char *gm = (char *)gmObj;
    {
        CopyViewBlock(gm + 0x500, gm + 0x6E0);
        *(CVec4 *)(gm + 0x660) = *(const CVec4 *)pos;
        *(float *)(gm + 0x664) += 0.5f;
        D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)(gm + 0x9D0));
        memcpy(gm + 0x540, gm + 0x9D0, 0x40);                           // the device's projection, now the probe's
        *(int *)(gm + 0x998) = 0x80;
        *(int *)(gm + 0x99C) = 0x80;
        *(int *)(gm + 0x990) = 0;
        *(int *)(gm + 0x994) = 0;
        *(float *)(gm + 0x9A0) = 1.0f;
        *(float *)(gm + 0x9A4) = 1.0f;
        *(int *)(gm + 0x9C4) = 0x901;
        CVec2 window, offset;        // as RenderLobbyCube: window (stack) = 1, offset (EDX) = 0
        window.x = 1.0f;
        window.y = 1.0f;
        offset.x = 0.0f;
        offset.y = 0.0f;
        for (int face = 0; face < 6; face++) {
            SetCubeFaceView((SCubeProbe *)(gm + 0x9D0), (const CVec4 *)(gm + 0x660), face);
            memcpy(gm + 0x500, gm + 0xA10, 0x40);
            D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)(gm + 0x500));
            BuildFrustumPlanes((CFrustumPlanes *)(gm + 0x680), *(const CMatrix *)(gm + 0xA50), window, offset, 0.1f, 200.0f);
            XGMatrixMultiply((XGMATRIX *)(gm + 0x580), (XGMATRIX *)(gm + 0x500), (XGMATRIX *)(gm + 0x540));
            XGMatrixTranspose((XGMATRIX *)(gm + 0x5C0), (XGMATRIX *)(gm + 0x580));
            BuildTexProjMatrix((const CMatrix *)(gm + 0xA50), gmObj, (CMatrix *)(gm + 0x620));
            D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
            RenderStreamCube((CWorldStream *)stream);
            if (g_environment.m_14C) {
                float c[4];
                c[0] = 0.5f;
                c[1] = 1.0f;
                c[2] = 1.0f;
                c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
                D3DDevice_SetVertexShaderConstant1(0x60, c);
                BeginEffectPass();
                CubeDrawEffectStrip(4);
                CubeDrawEffectStrip(5);
                EndEffectPass();
            }
            g_environment.SpawnFlareB();
        }
        *(int *)(gm + 0x9C4) = 0x900;
        CopyViewBlock(gm + 0x6E0, gm + 0x500);
        D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)(gm + 0x500));
        D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)(gm + 0x540));
    }
}

void __stdcall Mvp_SetupViewCamera_3FA20(CGraphicsManager *gmObj, void *pos, int view)
{
    char *gm = (char *)gmObj;
    const int *cubeFlags = (const int *)((char *)&g_raceState + 0x0C);   // 0x73A190 / 0x73A194
    if (cubeFlags[0] | cubeFlags[1])
        Mvp_CubeFaces(gmObj, pos, (char *)&g_world + 0x12ADC8 + view * 0x1CC);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
}

#endif   // old 0x3FA20 draft
