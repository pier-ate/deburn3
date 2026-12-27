// The view passes of CGraphicsManager: bloom, the environment cube maps that the cars reflect, the blur at speed, the view block
// (matrices and shader constants of the current view) and the loading of the water textures.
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

// The file's own constants, in the game's order.
const float krCubeProbeNear = 0.2f;                                     // the clip planes of the cube map's six views
const float krCubeProbeFar  = 10000.0f;
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0

// From include/frontend/feview.h, which can't be included next to <xtl.h> (cg1/twod.h clash).
struct CFeViewRecord;
void FeViewPassA(CFeViewRecord *rec);                            // 0x41480
void FeViewPassB(CFeViewRecord *rec);                            // 0x41EC0

// The camera block copied between the live and saved copies (0x174 bytes): four 4x4 matrices,
// a 24-byte record, five vectors and a trailing dword. It is copied member by member.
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

// The view-constant block of the manager at +0x500 as 0x40660 fills it.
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

// Copies the render target's +0x78/+0x7C pair to the manager and refreshes its view block. Must stay an inlined helper: all
// callers in the game (0x135C7, 0x3DA87, 0x1AE7AB) have it inline in the same form.
static __forceinline void RefreshViewBlock(CGraphicsManager *gm, char *target)
{
    *(int *)((char *)gm + 0x998) = *(int *)(target + 0x78);
    *(int *)((char *)gm + 0x99C) = *(int *)(target + 0x7C);
    UpdateViewBlock(gm, (char *)gm + 0x500);
}

// FUNCTION: 0x0003d9e0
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
bool g_blurEffectsOn = false;           // 0x004A1D28

// RwXbSetStageState with the count read a second time to raise it, as the game has it in one place of CompositeView.
static __forceinline void CvStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    if (!g_rwXbStageStateDirty[type][stage]) {
        g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]][stage] = type;
        g_rwXbStageStateDirty[type][stage] = 1;
        g_rwXbStageStateNumDirty[stage]++;
    }
    g_rwXbStageState[type][stage] = value;
}

// CompositeView and RenderBloom call D3DDevice_End 0x350320, all other users have it inline. inline_depth(0) keeps it a call here.
#pragma inline_depth(0)
static __forceinline void EndOutOfLine() { D3DDevice_End(); }
#pragma inline_depth()
void __stdcall RestoreBackBuffer(CGraphicsManager *gm);

// FUNCTION: 0x0003da90 ?CompositeView@CGraphicsManager@@QAEXPBM@Z
// Composites the view's off-screen scene (+0x890, stage 0) and its quarter-size copy (+0x8D8, stage 1)
// into the back buffer through the manager's shaders (+0x494 / +0x4A4), pixel constant 0 =
// (0, 0, 0, min(view[1] / 2, 1)). The two-player crash split draws one half of the screen per call
// (top half on even g_compositeParity, bottom half on odd); every other case draws one full quad.
// The stage/render states go through RenderWare's caches (RwXbSet*State). The mix of CvStageState and RwXbSetStageState, the
// order of ih and texQ and the split arm in front must stay as they are.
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

// ONLY-MATCHING: aligns RenderBloom's stack to 16 bytes, as in the game, although its locals are plain floats. An aligned local
// in RenderBloom itself would change how D3DDevice_SetRenderTargetFast gets its parameters.
static __forceinline void BloomAlignFrame() { CONV_ALIGN16_OBJ(); }

// x, y and z of a pixel-shader constant (w is left as it was: the game never writes it).
static __forceinline void BloomFill3(float *v, float s)
{
    v[0] = s;
    v[1] = s;
    v[2] = s;
}

// The view rectangle scaled by `s` as the scissor of the pass. Must use FloatToInt, not a cast (a cast calls _ftol2).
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
    struct {                                // one struct: separate locals get other places on the stack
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
    // ONLY-MATCHING: a named NULL: with a literal the library's SetTexture is expanded inline here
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
// Must stay a wrapper: the cube renderers below align the stack, and a direct call from them changes how DrawEffectStrip gets
// `mode` in the whole program.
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
void __stdcall RenderStreamCube(CWorldStream *stream);                  // 0x1ADA40 (debug/entitymgr.cpp)
void __stdcall SetScreenSpaceOffsetCall(float x, float y);              // 0x34E4E0 (D3DDevice_SetScreenSpaceOffset, called out of line here)

// Draws the world stream of one view. Must stay a wrapper, for the same reason: a direct call changes RenderStreamCube, 0x1ADD60
// and CLightVolume::Setup 0x3A740.
static __forceinline void DrawViewStream(int view)
{
    RenderStreamCube((CWorldStream *)((char *)g_worldStreams + view * 0x1CC));
}
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out);
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// FUNCTION: 0x0003fa20 ?RenderEnvCube@@YGXPAVCGraphicsManager@@PBUCVec4@@H@Z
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
    // The 90 degree frustum of a cube face is the unit square at unit distance: window 1, offset 0.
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
// Makes the back buffer the render target again, keeping the manager's depth buffer.
void __stdcall RestoreBackBuffer(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    D3DSurface *backBuffer = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget(backBuffer, *(D3DSurface **)((char *)gm + 0x868));
    D3DResource_Release(backBuffer);
}

// FUNCTION: 0x00040310 ?BuildTexProjMatrix@@YGXPBUCMatrix@@PAVCGraphicsManager@@PAU1@@Z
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
    c = cam->row[2] * 0.5f;             // must be formed in c and then copied to h, not directly in h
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
    XGMatrixTranspose((XGMATRIX *)view->vsConst, (XGMATRIX *)((char *)view + 0x580));
    D3DDevice_SetVertexShaderConstant4(0x70, view->vsConst);
    view->dirty = 0x901;
}

// FUNCTION: 0x000405f0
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
// Refreshes the view block of the manager from the active render target: its camera's position, the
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
    // Must be stored through a reference: a direct store comes one instruction later.
    int &field170 = b->field170;
    field170 = *(int *)(rt + 0x84);
    D3DDevice_GetTransform(D3DTS_VIEW, (D3DMATRIX *)b->view);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)b->proj);
    D3DDevice_GetViewport(&b->viewport);
    XGMatrixMultiply((XGMATRIX *)b->viewProj, (XGMATRIX *)b->view, (XGMATRIX *)b->proj);
    XGMatrixTranspose((XGMATRIX *)b->viewProjT, (XGMATRIX *)b->viewProj);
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

// The per-level swizzle: always on, except in a test link without the C runtime, which the XG calls crash.
#if defined(B3_LINK_LIBCMT) || !defined(B3_WHOLE_PROGRAM)
#define WATER_SWIZZLE
#endif

// FUNCTION: 0x00040820 ?LoadWaterTextures@@
// Loads the water's textures: the "WaterFresnel" texture from the HUD dictionary, then the 17 bump
// maps Graphics/<n>.bum (128x128 V8U8, three mip levels). Each level is read from the file into the
// locked texture memory, then swizzled through a temporary linear copy. `out` receives the 18 textures.
bool __stdcall LoadWaterTextures(CTexture **out)
{
    CONV_STACK(out);
    *out = g_hudTextures->Find("WaterFresnel");
    for (int n = 0; n < 17; n++) {
        // Must stay: the texture pointer is read from its array slot at every use, and the full-size level is written out
        // in front of the loop over the two smaller ones.
        int width = 128;
        int height = 128;
        D3DLOCKED_RECT locked;
        char path[64];
        D3DSURFACE_DESC desc;
        _snprintf(path, 64, "Graphics/%d.bum", n);
        CFile *file = g_fileDevice->OpenFile(path, 1);
        D3DDevice_CreateTexture(width, height, 3, 0, D3DFMT_V8U8, 0, &((D3DTexture **)out)[n + 1]);
        {
            D3DTexture_GetLevelDesc(((D3DTexture **)out)[n + 1], 0, &desc);
            D3DTexture_LockRect(((D3DTexture **)out)[n + 1], 0, &locked, NULL, 0);
            file->Read(locked.pBits, height * width * 2);
#ifdef WATER_SWIZZLE
            DWORD bpp = XGBytesPerPixelFromFormat(desc.Format);
            DWORD bytes = desc.Height * (bpp * desc.Width);
            void *linear = operator new(bytes);      // operator new (0x243872), not malloc
            memcpy(linear, locked.pBits, bytes);
            XGSwizzleRect(linear, 0, NULL, locked.pBits, desc.Width, desc.Height, NULL, bpp);
            operator delete(linear);                 // 0x24386D (`jmp free`)
#endif
        }
        for (int level = 1; level < 3; level++) {
            height >>= 1;
            width >>= 1;
            // ONLY-MATCHING: two equal arms (the same slot either way): only the register of the texture pointer below changes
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
// The game's own code is assembly here too: the compiler would not write it like this (0x40AFE).
// Must stay `extern inline`: its callers then assume that it changes every XMM register, as in the game.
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
// Creates the 128x128 cube-map probe: its projection, the cube texture, a depth surface and the
// six face surfaces, each locked once and cleared.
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
// FUNCTION: 0x00040cf0
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face)
{
    CONV_STACK_ASM(probe);              // must be the _ASM form, not CONV_STACK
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
    m.row[3] = p;                       // must stand in front of the world copy
    CMatrix *world = (CMatrix *)((char *)probe + 0x80);
    world->row[0] = m.row[0];
    world->row[1] = m.row[1];
    world->row[2] = m.row[2];
    world->row[3] = p;
    NormaliseLook(&m);
    // ONLY-MATCHING: the last four stores must go through a byte pointer taken after the memcpy.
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

// ---- The blur at speed: FeViewPassA (0x41480) and FeViewPassB (0x41EC0) ----
// FeViewDrawPasses 0x42AD0 runs them on frames where BlurSetup gives no zoom blur (in the race, every frame). The record is
// g_graphicsManager.m_currentView2 (0x4D6340 in the race), see SFeViewBlurRec.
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
    unsigned char oneQuad;              // +0x30 selects the one-quad variant (set in the race under cover, e.g. in tunnels)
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

// The vertex positions of FeViewPassA's quads over the w x h target. The sizes must be passed as ints and converted at each use.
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

// An int member of the graphics manager by its offset. 0x4F8 / 0x4FC: width and height of the screen, 0x604 / 0x60C: top and height
// of the view (the device viewport's Y and Height).
static __forceinline int BlurGmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

// FUNCTION: 0x00041480 FeViewPassA
// First pass of the speed blur: the back buffer is drawn into gm+0x8A8 (320x240) with four taps per pixel, shifted inward
// (vertically only at the outer edge), so the picture is smeared towards the centre, the more the nearer a pixel is to the edge
// of the screen. Two quads (top and bottom half), or one when rec->oneQuad is set. Pixel shader gm+0x474 averages the taps.
void FeViewPassA(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // must stay: the game aligns the stack here to 16 bytes
    CONV_ALIGN_NEED();                  // must stay: FeViewDrawPasses 0x42AD0 aligns the stack for this call
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    char *gm = (char *)&g_graphicsManager;
    // Tap k lies o<k> / p[k - 1] texels inside the edge. p0 must be a variable: it gives the copies of y0 and y1 that the game
    // makes for tap 0 (0x41868, 0x41B16).
    float p0 = 0.0f;
    float p[3];                                     // must be one array, not three floats
    float o1 = rec->tapX;
    o1 *= 3.0f;
    p[0] = (float)(BlurGmInt(0x4FC) / 2) / (float)(BlurGmInt(0x4F8) / 2) * rec->tapY;
    p[0] *= 3.0f;
    float o2 = o1 * 2.0f;
    p[1] = p[0] * 2.0f;
    float o3 = o1 * 3.0f;
    p[2] = o1 * 3.0f;                               // the game uses tapX here too, not tapY (0x4150C)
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
    // Must be one struct for all three quads: the number of arrays among the locals decides the places of the floats on the stack.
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
    if (rec->oneQuad) {                 // must stay: tested again here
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

// FUNCTION: 0x00041ec0 FeViewPassB
// Second pass of the speed blur: the 320x240 target gm+0x8A8 drawn back over the screen with
// SRCALPHA / INVSRCALPHA, PS gm+0x478 (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps
// 6/12/18 x tapX texels plus the D3D half-texel constant 0.53125, stage 3 = the mask in normalised coordinates.
// One quad when rec->oneQuad is set, otherwise two (top and bottom halves). The mask's top coordinate is 0.5 - centreY / mv
// with one quad (0x4209D), but 0.5 with two: the upper half of the screen then gets one row of the mask.
void FeViewPassB(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // must stay: the game aligns the stack here to 16 bytes
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    int w2 = BlurGmInt(0x4F8) / 2, h2i = BlurGmInt(0x4FC) / 2;
    float hw = (float)(BlurGmInt(0x4F8) / 2);
    float hh = (float)(BlurGmInt(0x4FC) / 2);
    // The tap rectangle. left and top must be variables although they are 0: they give the copies that the game makes of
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
    // Must be three separate arrays here: with one q[2][4] the floats get other places on the stack.
    SScreenBlurVertex one[4];
    SScreenBlurVertex qa[4], qb[4];         // top half, bottom half
    const float K = 0.53125f;               // D3D constant 0x35BEE0
    // Must be one variable each for both arms.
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
// Runs the two passes of the speed blur, unless they are switched off or this is the two-player crash mode.
void FeViewDrawPasses(CFeViewRecord *rec)
{
    if (g_graphicsManager.m_feViewPasses && (void *)g_session != (void *)&g_game.crashSetup2P) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
}

#if 0  // an older version of RenderEnvCube above, not built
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

#endif
