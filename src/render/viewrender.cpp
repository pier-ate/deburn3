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
#include "game/b3game.h"                // g_game.crashSetup2P
#include "cg1/viewfrustum.h"
#include "game/eventrequest.h"
#include "render/graphicsmgr.h"
#include "render/viewrender.h"
#include "render/blurview.h"
#include "rw/rwcore.h"
#include "vehicle/snapshotbuffer.h"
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
void SpeedBlurPassA(SBlurView *rec);                                // 0x41480
void SpeedBlurPassB(SBlurView *rec);                                // 0x41EC0

struct SViewMat { float f[16]; };
struct SViewRec { int d[6]; };          // the viewport (D3DVIEWPORT8)
// The camera block copied between the live and saved copies (0x174 bytes, the SViewConstBlock below): four 4x4 matrices,
// a 24-byte record, five vectors and a trailing dword. It is copied member by member.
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
    int            pos[3];              // +0x160 the camera's position (raw dwords)
    int            pad16C;
    int            farPlane;            // +0x170 the distance of the far plane (a float, copied as an integer)
};

// The RwFrame of the view's camera: its world matrix. (GetFrustumPlanes reads the RwCamera's frustum planes, as a CCameraPlanes.)
struct SCameraFrame
{
    char  pad0[0x50];
    float cam[4][4];                    // +0x50 camera matrix: left, up, at, position
};

#include "cg1/frustum.h"
#include "world/environment.h"
#include "world/staticworld.h"          // GARAGELISTS_

#include "game/racers.h"
#include "vehicle/vehiclesim.h"

// Copies the view's size to the manager and refreshes its view block. Must stay an inlined helper: all
// callers in the game (0x135C7, 0x3DA87, 0x1AE7AB) have it inline in the same form.
static __forceinline void RefreshViewBlock(CGraphicsManager *gm, const SRenderView *target)
{
    gm->m_viewWidth = target->width;
    gm->m_viewHeight = target->height;
    UpdateViewBlock(gm, gm->m_viewMatrix);
}

// FUNCTION: 0x0003d9e0
// Starts drawing into a view. `pass`: 0 = the whole screen (HUD and menus), 1 and 2 = the players' views.
// For the whole screen the viewport is the safe area (no strips at the top and the bottom). Then records the active render target's size, resets the view origin and
// refreshes the shader constants.
void CGraphicsManager::StartView(int pass)
{
    BeginView(pass);
    if (pass == 0) {
        D3DVIEWPORT8 vp;
        vp.X = m_safeAreaLeft;
        vp.Y = m_safeAreaTop;
        vp.Width = m_safeAreaWidth;
        vp.Height = m_displayHeight - m_safeAreaTop * 2;
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        D3DDevice_SetViewport(&vp);
    }
    const SRenderView *view = (const SRenderView *)m_currentView;
    int windowX = *(const int *)&view->camera->viewWindowX;     // copied as integers: floats would go through an XMM register
    *(int *)&m_viewWindowX = windowX;
    int windowY = *(const int *)&view->camera->viewWindowY;
    *(int *)&m_viewWindowY = windowY;
    m_viewX = 0;
    m_viewY = 0;
    RefreshViewBlock(this, view);
}

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80 (gamemodes/onlinemodeglobals.h)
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
// Composites the view's off-screen scene (+0x890, stage 0) and its bloom, a quarter as large (+0x8D8, stage 1; RenderBloom),
// into the back buffer through the manager's shaders (+0x494 / +0x4A4), pixel constant 0 =
// (0, 0, 0, min(view[1] / 2, 1)), the bloom's strength. The two-player split screen (g_splitScreenStage) draws one half of the screen
// per call (top half on even g_compositeParity, bottom half on odd); every other case draws one full quad.
// The stage/render states go through RenderWare's caches (RwXbSet*State). The mix of CvStageState and RwXbSetStageState, the
// order of ih and texQ and the split arm in front must stay as they are.
void CGraphicsManager::CompositeView(const float *view)
{
    RestoreBackBuffer(this);
    bool split = g_session == &g_splitScreenStage && !g_crashSceneActive;
    g_rwXbStageTexture[0] = m_blurSurfaces[0];
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    CvStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    CvStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    CvStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetVertexShader(m_compositeVS);
    RwXbSetPixelShader(m_compositePS);
    CVec4 c;                                // the aligned local behind the game's `and esp,-16` frame
    float cw = view[1] > 2.0f ? 1.0f : view[1] * 0.5f;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = cw;
    D3DDevice_SetPixelShaderConstant(0, &c, 1);
    g_rwXbStageTexture[0] = m_blurSurfaces[0];
    g_rwXbStageTexture[1] = m_blurSurfaces[3];
    int ih;
    float texH, texQ;
    if (split) {
        texH = 240.0f;
        ih = m_displayHeight / 2;
        texQ = 60.0f;
    } else {
        texH = 480.0f;
        ih = m_displayHeight - m_safeAreaTop;
        texQ = 120.0f;
    }
    RwXbFlushRenderStates();
    D3DDevice_Begin(D3DPT_QUADLIST);
    static int g_compositeParity;           // 0x007547A0 (call counter: which half of the two-player split screen is drawn)
    if (split) {
        if (g_compositeParity % 2 == 0) {
            D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)m_safeAreaTop);
            D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight), (float)m_safeAreaTop);
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight), (float)ih);
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)ih);
        } else {
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight), (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight),
                                      (float)(m_displayHeight - m_safeAreaTop));
            D3DDevice_SetVertexData2f(9, 0.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)(m_displayHeight - m_safeAreaTop));
        }
        g_compositeParity++;
    } else {
        D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)m_safeAreaTop);
        D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight), (float)m_safeAreaTop);
        D3DDevice_SetVertexData2f(9, 640.0f, texH);
        D3DDevice_SetVertexData2f(10, 160.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)(m_displayWidth - m_safeAreaRight), (float)ih);
        D3DDevice_SetVertexData2f(9, 0.0f, texH);
        D3DDevice_SetVertexData2f(10, 0.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)m_safeAreaLeft, (float)ih);
    }
    EndOutOfLine();
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_rwXbStageTexture[1] = 0;
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
}

// One vertex of the bloom passes' screen-covering triangles: four (or three) texture-coordinate sets
// (attributes 9..12) then the position (attribute 0), written by the original as inline
// D3DDevice_SetVertexData2f calls, all unrolled.
static __forceinline void BloomVert4(float tap0U, float tap0V, float tap1U, float tap1V, float tap2U, float tap2V, float tap3U, float tap3V,
                                     float x, float y)
{
    D3DDevice_SetVertexData2f(9, tap0U, tap0V);
    D3DDevice_SetVertexData2f(10, tap1U, tap1V);
    D3DDevice_SetVertexData2f(11, tap2U, tap2V);
    D3DDevice_SetVertexData2f(12, tap3U, tap3V);
    D3DDevice_SetVertexData2f(0, x, y);
}

static __forceinline void BloomVert3(float tap0U, float tap0V, float tap1U, float tap1V, float tap2U, float tap2V, float x, float y)
{
    D3DDevice_SetVertexData2f(9, tap0U, tap0V);
    D3DDevice_SetVertexData2f(10, tap1U, tap1V);
    D3DDevice_SetVertexData2f(11, tap2U, tap2V);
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
//      Unless `noTrail` (the camera has just cut to another view) it blends over the previous frame's bloom: ONE +
//      CONSTANTALPHA, alpha = view[2] * 244.
// view[0] is the track's own threshold, but it is not read: the threshold is always 0.75.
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
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, D3DTSS_MINFILTER, D3DTEXF_POINT);
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, D3DTSS_ADDRESSU, D3DTADDRESS_BORDER);
        RwXbSetStageState(s, D3DTSS_ADDRESSV, D3DTADDRESS_BORDER);
    }
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, D3DTSS_BORDERCOLOR, 0);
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
        RwXbSetStageState(s, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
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
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    } else {
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_CONSTANTALPHA);
        RwXbSetRenderState(D3DRS_BLENDCOLOR, (RwUInt32)(int)(view[2] * 244.0f) << 24);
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
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
        RwXbSetStageState(s, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    }
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
}

static __forceinline void CopyViewBlock(const void *src, void *dst)
{
    *(SViewBlock *)dst = *(const SViewBlock *)src;
}
void BeginEffectPass();                                                 // 0x323D0 (skydome.cpp)
void EndEffectPass();                                                   // 0x324A0
void DrawSkyDome(int mode);                                         // 0x32580
// Must stay a wrapper: the cube renderers below align the stack, and a direct call from them changes how DrawSkyDome gets
// `mode` in the whole program.
static __forceinline void CubeDrawSkyDome(int mode) { DrawSkyDome(mode); }

class CWorldStream;
void __stdcall RenderStreamCube(CWorldStream *stream);                  // 0x1ADA40 (world/entitymgr.cpp)
void __stdcall SetScreenSpaceOffsetCall(float x, float y);              // 0x34E4E0 (D3DDevice_SetScreenSpaceOffset, called out of line here)

// Draws the world stream of one view. Must stay a wrapper, for the same reason: a direct call changes RenderStreamCube, 0x1ADD60
// and CInstancedMesh::Setup 0x3A740.
static __forceinline void DrawViewStream(int view)
{
    RenderStreamCube((CWorldStream *)((char *)g_worldStreams + view * 0x1CC));
}
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out);
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// FUNCTION: 0x0003fa20 ?RenderEnvCube@@YGXPAVCGraphicsManager@@PBUCVec4@@H@Z
// The race version of RenderLobbyCube (0x3FEE0), called per view by RenderWorldView 0x1AE340 with pos = the position of the
// view's player car. Without a track (the track id g_raceState+0x0C/+0x10, 0x73A190/94, is zero) only the scene is made the
// render target again. Otherwise it renders the six faces of the probe at gm+0x9D0 from `pos` raised by
// 0.5 (see RenderLobbyCube for the block layout); each face draws the view's world stream with the
// stream cube pass 0x1ADA40 (g_worldStreams[view], stride 0x1CC) instead of the three mesh lists.
// Here the screen-space offset is zeroed by an out-of-line call to 0x34E4E0 (the lobby inlines it).
void __stdcall RenderEnvCube(CGraphicsManager *gmObj, const CVec4 *pos, int view)
{
    CGraphicsManager *gm = gmObj;
    const int *cubeFlags = &g_raceState.trackIdLo;   // 0x73A190 / 0x73A194
    if (!(cubeFlags[0] | cubeFlags[1])) {
        D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
        return;
    }
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    SetScreenSpaceOffsetCall(0.0f, 0.0f);
    CopyViewBlock(gm->m_viewMatrix, gm->m_savedViewBlock);
    *(CVec4 *)gm->m_eye = *pos;
    ((CVec4 *)gm->m_eye)->y += 0.5f;
    D3DDevice_SetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->m_cubeProbe.proj);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->m_projMatrix);
    gm->m_viewX = 0;
    gm->m_viewY = 0;
    gm->m_viewWidth = 0x80;
    gm->m_viewHeight = 0x80;
    gm->m_viewWindowX = 1.0f;
    gm->m_viewWindowY = 1.0f;
    gm->m_cullMode = D3DCULL_CCW;
    CVec2 window, offset;        // as RenderLobbyCube: window (stack) = 1, offset (EDX) = 0
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    for (int face = 0; face < 6; face++) {
        SetCubeFaceView(&gm->m_cubeProbe, (CVec4 *)gm->m_eye, face);
        *(D3DMATRIX *)gm->m_viewMatrix = *(D3DMATRIX *)gm->m_cubeProbe.view;
        D3DDevice_SetTransform(D3DTS_VIEW, (D3DMATRIX *)gm->m_viewMatrix);
        BuildFrustumPlanes((CFrustumPlanes *)gm->m_viewFrustum, *(CMatrix *)gm->m_cubeProbe.camera, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)gm->m_viewProjMatrix, (XGMATRIX *)gm->m_viewMatrix, (XGMATRIX *)gm->m_projMatrix);
        XGMatrixTranspose((XGMATRIX *)gm->m_viewProjTransposed, (XGMATRIX *)gm->m_viewProjMatrix);
        BuildTexProjMatrix((CMatrix *)gm->m_cubeProbe.camera, gmObj, (CMatrix *)gm->m_texProjMatrix);
        D3DDevice_Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL | D3DCLEAR_TARGET_A, 0, 1.0f, 0);
        DrawViewStream(view);
        if (g_environment.m_loaded) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = g_environment.m_skyTime * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawSkyDome(4);
            CubeDrawSkyDome(5);
            EndEffectPass();
        }
        g_environment.DrawReflectedSun();
    }
    gm->m_cullMode = D3DCULL_CW;
    D3DMATRIX *m = (D3DMATRIX *)gm->m_viewMatrix;
    CopyViewBlock(gm->m_savedViewBlock, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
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
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (world/entitymgr.cpp)
void __stdcall DrawTrackMeshLists(CMeshRenderer *renderer, int mode);   // 0x1AD350
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out);
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// FUNCTION: 0x0003fee0 ?RenderLobbyCube@@YGXPAVCGraphicsManager@@PBUCVec4@@@Z
// The lobby scene's environment cube map (called by 0x1AE6F0, the car-select/lobby 3D pass): renders
// the six faces of the cube probe at gm+0x9D0 from `pos` (a 16-byte aligned CVec4: the lobby car's
// position, or zero) raised by 0.5. The screen-space offset is zeroed for the faces; the view block
// gm+0x500..0x674 is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 =
// probe+0x40), the probe projection (gm+0x540 read back from the device), the frustum planes
// (gm+0x680), view*proj (gm+0x580, transposed to gm+0x5C0) and the texture-projection matrix
// (gm+0x620); depth, stencil and alpha are cleared (not the colour), then come the three mesh lists of
// g_meshRenderer, the sky dome (mode 4; mode 5 draws nothing) when g_environment.m_loaded, and the sun. Then
// the view block, the device view/projection, the screen-space offset and the off-screen scene as render target (gm+0x890/+0x868) are restored.
void __stdcall RenderLobbyCube(CGraphicsManager *gmObj, const CVec4 *pos)
{
    CGraphicsManager *gm = gmObj;
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    D3DDevice_SetScreenSpaceOffset(0.0f, 0.0f);
    CopyViewBlock(gm->m_viewMatrix, gm->m_savedViewBlock);
    *(CVec4 *)gm->m_eye = *pos;
    ((CVec4 *)gm->m_eye)->y += 0.5f;
    D3DDevice_SetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->m_cubeProbe.proj);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)gm->m_projMatrix);
    gm->m_viewX = 0;
    gm->m_viewY = 0;
    gm->m_viewWidth = 0x80;
    gm->m_viewHeight = 0x80;
    gm->m_viewWindowX = 1.0f;
    gm->m_viewWindowY = 1.0f;
    gm->m_cullMode = D3DCULL_CCW;
    // The 90 degree frustum of a cube face is the unit square at unit distance: window 1, offset 0.
    CVec2 window, offset;
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    for (int face = 0; face < 6; face++) {
        SetCubeFaceView(&gm->m_cubeProbe, (CVec4 *)gm->m_eye, face);
        *(D3DMATRIX *)gm->m_viewMatrix = *(D3DMATRIX *)gm->m_cubeProbe.view;
        D3DDevice_SetTransform(D3DTS_VIEW, (D3DMATRIX *)gm->m_viewMatrix);
        BuildFrustumPlanes((CFrustumPlanes *)gm->m_viewFrustum, *(CMatrix *)gm->m_cubeProbe.camera, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)gm->m_viewProjMatrix, (XGMATRIX *)gm->m_viewMatrix, (XGMATRIX *)gm->m_projMatrix);
        XGMatrixTranspose((XGMATRIX *)gm->m_viewProjTransposed, (XGMATRIX *)gm->m_viewProjMatrix);
        BuildTexProjMatrix((CMatrix *)gm->m_cubeProbe.camera, gmObj, (CMatrix *)gm->m_texProjMatrix);
        D3DDevice_Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL | D3DCLEAR_TARGET_A, 0, 1.0f, 0);
        DrawTrackMeshLists(&g_meshRenderer, GARAGELISTS_BEFORE_CAR);
        DrawTrackMeshLists(&g_meshRenderer, GARAGELISTS_AFTER_CAR);
        DrawTrackMeshLists(&g_meshRenderer, GARAGELISTS_LAST);
        if (g_environment.m_loaded) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = g_environment.m_skyTime * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawSkyDome(4);
            CubeDrawSkyDome(5);
            EndEffectPass();
        }
        g_environment.DrawReflectedSun();
    }
    gm->m_cullMode = D3DCULL_CW;
    D3DMATRIX *m = (D3DMATRIX *)gm->m_viewMatrix;      // view, then projection (as EndReflectView 0x405F0)
    CopyViewBlock(gm->m_savedViewBlock, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
}

// FUNCTION: 0x000402c0
// Makes the back buffer the render target again, keeping the manager's depth buffer.
void __stdcall RestoreBackBuffer(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    D3DSurface *backBuffer = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget(backBuffer, gm->m_bootDepthStencil);
    D3DResource_Release(backBuffer);
}

// FUNCTION: 0x00040310 ?BuildTexProjMatrix@@YGXPBUCMatrix@@PAVCGraphicsManager@@PAU1@@Z
// Builds the 3x4 texture-projection matrix of the current view from its camera matrix, which gives a point of the world its
// place on the screen as a texture coordinate (the water shows the mirrored sky with it): the x and y
// columns are the camera's left/up axes scaled by -0.5/size plus half the look axis, the z
// column the look axis, and the translation row is dotted against them (centred on 0.5). The
// source is a matrix laid out as four rows; the output is assembled in a local and block-copied.
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out)
{
    CONV_STACK(gm);
    const float *size = &gm->m_viewWindowX;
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
// Mirrors the view about the horizontal plane y = height (XGMatrixReflect, plane (0,1,0,-height)), for the water and for the shining
// floor of the garage, and pushes the new view-projection, transposed, as the vertex-shader constants. EndReflectView undoes it.
void CGraphicsManager::ReflectView(float height)
{
    D3DMATRIX *m = (D3DMATRIX *)m_viewMatrix;
    CopyViewBlock(m, m_savedViewBlock);
    XGPLANE plane(0.0f, 1.0f, 0.0f, -height);
    XGMATRIX reflect;
    XGMatrixReflect(&reflect, &plane);
    XGMatrixMultiply((XGMATRIX *)m, &reflect, (XGMATRIX *)m);
    XGMatrixMultiply((XGMATRIX *)m_viewProjMatrix, (XGMATRIX *)m, (XGMATRIX *)m_projMatrix);
    XGMatrixTranspose((XGMATRIX *)m_viewProjTransposed, (XGMATRIX *)m_viewProjMatrix);
    D3DDevice_SetVertexShaderConstant4(0x70, m_viewProjTransposed);
    m_cullMode = D3DCULL_CCW;
}

// FUNCTION: 0x000405f0
// Ends ReflectView: copies the saved camera block over the live one and pushes its view and projection transforms
// and shader constants to the device.
void __stdcall EndReflectView(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    D3DMATRIX *m = (D3DMATRIX *)gm->m_viewMatrix;
    CopyViewBlock(gm->m_savedViewBlock, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetVertexShaderConstant4(0x70, gm->m_viewProjTransposed);
    gm->m_cullMode = D3DCULL_CW;
}

// FUNCTION: 0x00040660 ?UpdateViewBlock@@YGXPAVCGraphicsManager@@PAX@Z
// Refreshes the view block of the manager from the current view: its camera's position, the
// device's view/projection matrices and viewport, their product (and its transpose, the shader
// constants), the texture-projection matrix of the camera, and the planes of the view's frustum.
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *blockArg)
{
    CONV_STACK(gm);
    SViewConstBlock *b = (SViewConstBlock *)blockArg;
    RwCamera *camera = ((SRenderView *)gm->m_currentView)->camera;
    const int *camPos = (const int *)((SCameraFrame *)camera->parentFrame)->cam[3];
    for (int k = 0; k < 3; k++)
        b->pos[k] = camPos[k];
    // Must be stored through a reference: a direct store comes one instruction later.
    int &farPlane = b->farPlane;
    farPlane = *(int *)&camera->farPlane;
    D3DDevice_GetTransform(D3DTS_VIEW, (D3DMATRIX *)b->view);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)b->proj);
    D3DDevice_GetViewport(&b->viewport);
    XGMatrixMultiply((XGMATRIX *)b->viewProj, (XGMATRIX *)b->view, (XGMATRIX *)b->proj);
    XGMatrixTranspose((XGMATRIX *)b->viewProjT, (XGMATRIX *)b->viewProj);
    CMatrix cam;
    const float (*src)[4] = ((SCameraFrame *)camera->parentFrame)->cam;
    for (int i = 0; i < 4; i++) {
        cam.row[i].x = src[i][0];
        cam.row[i].y = src[i][1];
        cam.row[i].z = src[i][2];
    }
    BuildTexProjMatrix(&cam, gm, &b->texMatrix);
    ((CCameraPlanes *)camera)->GetFrustumPlanes((CFrustumPlanes *)gm->m_viewFrustum);
}

// The per-level swizzle: always on, except in a test link without the C runtime, which the XG calls crash.
#if defined(B3_LINK_LIBCMT) || !defined(B3_WHOLE_PROGRAM)
#define WATER_SWIZZLE
#endif

// FUNCTION: 0x00040820 ?LoadWaterTextures@@
// Loads the water's textures: the "WaterFresnel" texture from the HUD dictionary, then the 17 bump
// maps Graphics/<n>.bum (128x128 V8U8, three mip levels). Each level is read from the file into the
// locked texture memory, then swizzled through a temporary linear copy. `out` receives the 18 textures.
bool __stdcall LoadWaterTextures(CGtTexture **out)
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
extern inline void __stdcall InvertRigid(CMatrix *m)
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
// six face surfaces. Of each face only the first 0x8000 bytes are cleared, half of its 0x10000.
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
// the face's camera matrix (side/up/look rows for +X,-X,+Y,-Y,+Z,-Z, translation = `pos`),
// stores it at +0x80 and its inverse (InvertRigid) at +0x40.
// FUNCTION: 0x00040cf0
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face)
{
    CONV_STACK_ASM(probe);              // must be the _ASM form, not CONV_STACK
    CONV_STACK_ASM(pos);
    D3DDevice_SetRenderTarget(probe->faces[face], probe->depth);
    CMatrix m;
    CVec4 v;
    switch (face) {
    case D3DCUBEMAP_FACE_POSITIVE_X:
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[0] = v;
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_X:
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[0] = v;
        break;
    case D3DCUBEMAP_FACE_POSITIVE_Y:
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_Y:
        v.x = 0.0f; v.y = -1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case D3DCUBEMAP_FACE_POSITIVE_Z:
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_Z:
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    }
    CVec4 p;
    p = *pos;
    m.row[3] = p;                       // must stand in front of the world copy
    CMatrix *world = (CMatrix *)probe->camera;
    world->row[0] = m.row[0];
    world->row[1] = m.row[1];
    world->row[2] = m.row[2];
    world->row[3] = p;
    InvertRigid(&m);
    // ONLY-MATCHING: the last four stores must go through a byte pointer taken after the memcpy.
    memcpy(probe->view, &m, sizeof(CMatrix));
    char *base = (char *)probe;
    ((CMatrix *)(base + 0x40))->row[0].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[1].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[2].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[3].w = 1.0f;
}

// FUNCTION: 0x00040F90
// The states of the blur at speed (SpeedBlurPassA and B): opaque, no depth, no culling, dither,
// all four stages clamped, vertices in screen coordinates with four texture coordinates, and the pixel shader that averages
// the four stages.
void SetSpeedBlurPassStates()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS);
}

// FUNCTION: 0x00041270
// The end of a blur over the screen: depth test and writes and culling on again, no dither, no textures, and all four stages
// back to wrapping.
void EndScreenBlurStates()
{
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_DITHERENABLE, FALSE);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    g_rwXbStageTexture[2] = NULL;
    g_rwXbStageTexture[3] = NULL;
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetStageState(2, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(2, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
}

// ---- The blur at speed: SpeedBlurPassA (0x41480) and SpeedBlurPassB (0x41EC0) ----
// In a race RenderWorldView calls DrawSpeedBlur 0x42AD0 in frames without a zoom blur (BlurSetup: no boost, no change of the camera,
// no explosion) while the view's player does not crash; in the menus FeEndView runs the two passes itself. The record is
// g_graphicsManager.m_currentBlurView (0x4D6340 in the race), a SBlurView.
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex               // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

static __forceinline void BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

// One tap (0 to 3) of one vertex.
static __forceinline void SetBlurTap(SScreenBlurVertex *vertex, int tap, float u, float v)
{
    vertex->t[tap][0] = u;
    vertex->t[tap][1] = v;
}

// The vertex positions of SpeedBlurPassA's quads over the w x h target. The sizes must be passed as ints and converted at each use.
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

// FUNCTION: 0x00041480 SpeedBlurPassA
// First pass of the speed blur: the back buffer is drawn into gm+0x8A8 (320x240) with four taps per pixel, shifted inward
// (vertically only at the outer edge), so the picture is smeared towards the centre, the more the nearer a pixel is to the edge
// of the screen. Two quads (top and bottom half), or one when rec->oneQuad is set. Pixel shader gm+0x474 averages the taps.
void SpeedBlurPassA(SBlurView *recp)
{
    CONV_ALIGN16_OBJ();                 // must stay: the game aligns the stack here to 16 bytes
    CONV_ALIGN_NEED();                  // must stay: DrawSpeedBlur 0x42AD0 aligns the stack for this call
    const SBlurView *rec = recp;
    // Tap k lies insetX<k> / insetY[k - 1] texels inside the edge. insetY0 must be a variable: it gives the copies of y0 and y1 that
    // the game makes for tap 0 (0x41868, 0x41B16).
    float insetY0 = 0.0f;
    float insetY[3];                                // must be one array, not three floats
    float insetX1 = rec->tapX;
    insetX1 *= 3.0f;
    insetY[0] = (float)(g_graphicsManager.m_blurSourceHeight / 2) / (float)(g_graphicsManager.m_blurSourceWidth / 2) * rec->tapY;
    insetY[0] *= 3.0f;
    float insetX2 = insetX1 * 2.0f;
    insetY[1] = insetY[0] * 2.0f;
    float insetX3 = insetX1 * 3.0f;
    insetY[2] = insetX1 * 3.0f;                     // the game uses tapX here too, not tapY (0x4150C)
    // The part of the back buffer that is read (x0, y0 to x1, y1), moved sideways by dx when the centre of the blur is not in the
    // middle.
    float x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
    float x0 = (float)g_graphicsManager.m_safeAreaLeft;
    float top = (float)g_graphicsManager.m_safeAreaTop;
    float y0 = (float)g_graphicsManager.m_viewport[1] + top;
    float y1 = (float)g_graphicsManager.m_viewport[3] - top;
    float ymid = (y1 - y0) * 0.5f + top;
    float shift = (float)g_graphicsManager.m_displayWidth * 0.5f - (float)g_graphicsManager.m_displayWidth * rec->centreX;
    shift *= 0.05f;
    float dx = 0.0f - shift;
    DWORD alpha = (DWORD)(int)(rec->strength * 255.0f) << 24;   // _ftol2 after the float set-up (0x415CA)
    // Must be one struct for all three quads: the number of arrays among the locals decides the places of the floats on the stack.
    struct { SScreenBlurVertex one[4], top[4], bottom[4]; } quads;
    SScreenBlurVertex (&one)[4] = quads.one, (&topQuad)[4] = quads.top, (&bottomQuad)[4] = quads.bottom;
    if (rec->oneQuad) {
        // One-quad variant (0x415E3..0x41851): one quad over the whole target, top taps / bottom taps,
        // diffuse alpha only (the game stores alpha << 24 without the 0xFFFFFF here).
        float leftU = dx + x0, rightU = dx + x1;
        int targetW = g_graphicsManager.m_blurSourceWidth / 2, targetH = g_graphicsManager.m_blurSourceHeight / 2;
        SetBlurTap(&one[0], 0, leftU, y0 + insetY0);
        SetBlurTap(&one[1], 0, rightU, y0 + insetY0);
        SetBlurTap(&one[2], 0, rightU, y1 - insetY0);
        SetBlurTap(&one[3], 0, leftU, y1 - insetY0);
        SetBlurTap(&one[0], 1, x0 + insetX1 + dx, y0 + insetY[0]);
        SetBlurTap(&one[1], 1, x1 - insetX1 + dx, y0 + insetY[0]);
        SetBlurTap(&one[2], 1, x1 - insetX1 + dx, y1 - insetY[0]);
        SetBlurTap(&one[3], 1, x0 + insetX1 + dx, y1 - insetY[0]);
        SetBlurTap(&one[0], 2, x0 + insetX2 + dx, y0 + insetY[1]);
        SetBlurTap(&one[1], 2, x1 - insetX2 + dx, y0 + insetY[1]);
        SetBlurTap(&one[2], 2, x1 - insetX2 + dx, y1 - insetY[1]);
        SetBlurTap(&one[3], 2, x0 + insetX2 + dx, y1 - insetY[1]);
        SetBlurTap(&one[0], 3, x0 + insetX3 + dx, y0 + insetY[2]);
        SetBlurTap(&one[1], 3, x1 - insetX3 + dx, y0 + insetY[2]);
        SetBlurTap(&one[2], 3, x1 - insetX3 + dx, y1 - insetY[2]);
        SetBlurTap(&one[3], 3, x0 + insetX3 + dx, y1 - insetY[2]);
        BlurOneQuadPos(one, targetW, targetH, alpha);
    } else {
        // Two quads (0x41856..0x41D26): top and bottom halves, split at the middle line.
        DWORD diffuse = alpha | 0xFFFFFF;
        float leftU = dx + x0, rightU = dx + x1;
        int targetW = g_graphicsManager.m_blurSourceWidth / 2, targetH = g_graphicsManager.m_blurSourceHeight / 2;
        SetBlurTap(&topQuad[0], 0, leftU, y0 + insetY0);
        SetBlurTap(&topQuad[1], 0, rightU, y0 + insetY0);
        SetBlurTap(&topQuad[2], 0, rightU, ymid);
        SetBlurTap(&topQuad[3], 0, leftU, ymid);
        SetBlurTap(&topQuad[0], 1, x0 + insetX1 + dx, y0 + insetY[0]);
        SetBlurTap(&topQuad[1], 1, x1 - insetX1 + dx, y0 + insetY[0]);
        SetBlurTap(&topQuad[2], 1, x1 - insetX1 + dx, ymid);
        SetBlurTap(&topQuad[3], 1, x0 + insetX1 + dx, ymid);
        SetBlurTap(&topQuad[0], 2, x0 + insetX2 + dx, y0 + insetY[1]);
        SetBlurTap(&topQuad[1], 2, x1 - insetX2 + dx, y0 + insetY[1]);
        SetBlurTap(&topQuad[2], 2, x1 - insetX2 + dx, ymid);
        SetBlurTap(&topQuad[3], 2, x0 + insetX2 + dx, ymid);
        SetBlurTap(&topQuad[0], 3, x0 + insetX3 + dx, y0 + insetY[2]);
        SetBlurTap(&topQuad[1], 3, x1 - insetX3 + dx, y0 + insetY[2]);
        SetBlurTap(&topQuad[2], 3, x1 - insetX3 + dx, ymid);
        SetBlurTap(&topQuad[3], 3, x0 + insetX3 + dx, ymid);
        BlurTopQuadPos(topQuad, targetW, targetH, diffuse);
        SetBlurTap(&bottomQuad[0], 0, leftU, ymid);
        SetBlurTap(&bottomQuad[1], 0, rightU, ymid);
        SetBlurTap(&bottomQuad[2], 0, rightU, y1 - insetY0);
        SetBlurTap(&bottomQuad[3], 0, leftU, y1 - insetY0);
        SetBlurTap(&bottomQuad[0], 1, x0 + insetX1 + dx, ymid);
        SetBlurTap(&bottomQuad[1], 1, x1 - insetX1 + dx, ymid);
        SetBlurTap(&bottomQuad[2], 1, x1 - insetX1 + dx, y1 - insetY[0]);
        SetBlurTap(&bottomQuad[3], 1, x0 + insetX1 + dx, y1 - insetY[0]);
        SetBlurTap(&bottomQuad[0], 2, x0 + insetX2 + dx, ymid);
        SetBlurTap(&bottomQuad[1], 2, x1 - insetX2 + dx, ymid);
        SetBlurTap(&bottomQuad[2], 2, x1 - insetX2 + dx, y1 - insetY[1]);
        SetBlurTap(&bottomQuad[3], 2, x0 + insetX2 + dx, y1 - insetY[1]);
        SetBlurTap(&bottomQuad[0], 3, x0 + insetX3 + dx, ymid);
        SetBlurTap(&bottomQuad[1], 3, x1 - insetX3 + dx, ymid);
        SetBlurTap(&bottomQuad[2], 3, x1 - insetX3 + dx, y1 - insetY[2]);
        SetBlurTap(&bottomQuad[3], 3, x0 + insetX3 + dx, y1 - insetY[2]);
        BlurBottomQuadPos(bottomQuad, targetW, targetH, diffuse);
    }
    // All four stages read the back buffer; the shader averages them.
    SetSpeedBlurPassStates();
    float shaderConstants[3][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.66f },
                                    { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, shaderConstants[0], 1);
    D3DDevice_SetPixelShaderConstant(1, shaderConstants[1], 1);
    D3DDevice_SetPixelShaderConstant(2, shaderConstants[2], 1);
    D3DSurface *src = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget((D3DSurface *)g_graphicsManager.m_blurSurfaces[1], NULL);
    for (int stage = 0; stage < 4; stage++)
        g_rwXbStageTexture[stage] = src;
    if (rec->oneQuad) {                 // must stay: tested again here
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)topQuad, sizeof(SScreenBlurVertex));
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)bottomQuad, sizeof(SScreenBlurVertex));
    }
    D3DResource_Release(src);
}

// The three blur taps of one SpeedBlurPassB vertex.
static __forceinline void SetBlurTaps(SScreenBlurVertex *vertex, float tap0U, float tap0V, float tap1U, float tap1V,
                                      float tap2U, float tap2V)
{
    vertex->t[0][0] = tap0U; vertex->t[0][1] = tap0V;
    vertex->t[1][0] = tap1U; vertex->t[1][1] = tap1V;
    vertex->t[2][0] = tap2U; vertex->t[2][1] = tap2V;
}

// FUNCTION: 0x00041ec0 SpeedBlurPassB
// Second pass of the speed blur: the 320x240 target gm+0x8A8 drawn back over the screen with
// SRCALPHA / INVSRCALPHA, PS gm+0x478 (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps
// 6/12/18 x tapX texels plus the D3D half-texel constant 0.53125, stage 3 = the mask in normalised coordinates.
// One quad when rec->oneQuad is set, otherwise two (top and bottom halves). The mask's top coordinate is 0.5 - centreY / maskHeight
// with one quad (0x4209D), but 0.5 with two: the upper half of the screen then gets the middle row of the mask from top to bottom,
// so that its blur changes only from side to side.
void SpeedBlurPassB(SBlurView *recp)
{
    CONV_ALIGN16_OBJ();                 // must stay: the game aligns the stack here to 16 bytes
    const SBlurView *rec = recp;
    int sourceW = g_graphicsManager.m_blurSourceWidth / 2, sourceH = g_graphicsManager.m_blurSourceHeight / 2;
    float right = (float)(g_graphicsManager.m_blurSourceWidth / 2);
    float height = (float)(g_graphicsManager.m_blurSourceHeight / 2);
    // The tap rectangle. left and top must be variables although they are 0: they give the copies that the game makes of
    // insetY1, insetY2, height and maskSpanU (0x420C3, 0x42444, 0x41F04, 0x42076).
    float left = 0.0f, top = 0.0f;
    float bottom = top + height;
    float middle = bottom * 0.5f;
    float viewportH = (float)g_graphicsManager.m_viewport[3];
    float viewportY = (float)g_graphicsManager.m_viewport[1];
    float ymid = viewportH * 0.5f + viewportY;
    float maskWidth = rec->sizeW * 2.5f;    // in widths of the screen
    float maskHeight = rec->sizeH * 2.5f;
    DWORD diffuse = (DWORD)(int)(rec->strength * 255.0f) << 24;
    float shift = ((float)sourceW * 0.5f - (float)sourceW * rec->centreX) * rec->tapX;
    shift *= 0.05f;
    float dx = 0.0f - shift;
    // How far the three taps lie inside the edge, in texels.
    float insetX1 = rec->tapX * 6.0f;
    float insetY1 = (float)sourceH / (float)sourceW * rec->tapX * 6.0f;
    float insetX2 = insetX1 * 2.0f;
    float insetY2 = insetY1 * 2.0f;
    float insetX3 = insetX1 * 3.0f;
    float insetY3 = insetY1 * 3.0f;
    // Must be three separate arrays here: with one q[2][4] the floats get other places on the stack.
    SScreenBlurVertex one[4];
    SScreenBlurVertex topQuad[4], bottomQuad[4];
    const float kHalfTexel = 0.53125f;      // D3D constant 0x35BEE0
    // maskLeft: the mask's coordinate at the left edge of the screen, maskSpanU: how much of the mask the screen's width covers.
    // Must be one variable each for both arms.
    float maskSpanU, maskLeft, x1;
    if (rec->oneQuad) {
        // Every vertex: position, mask coordinate, then the three taps.
        BlurVertex(&one[0], (float)g_graphicsManager.m_safeAreaLeft, (float)g_graphicsManager.m_safeAreaTop + viewportY, diffuse);
        maskSpanU = 1.0f / maskWidth;
        maskLeft = 0.5f - (left + maskSpanU) * rec->centreX;
        float maskSpanV = 1.0f / maskHeight;
        float maskTop = 0.5f - rec->centreY * maskSpanV;
        SetBlurTap(&one[0], 3, maskLeft, maskTop);
        SetBlurTaps(&one[0], insetX1 + dx + kHalfTexel, top + insetY1, insetX2 + dx + kHalfTexel, top + insetY2,
                    insetX3 + dx + kHalfTexel, top + insetY3);
        x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
        BlurVertex(&one[1], x1, (float)g_graphicsManager.m_safeAreaTop + viewportY, diffuse);
        SetBlurTap(&one[1], 3, maskLeft + maskSpanU, maskTop);
        SetBlurTaps(&one[1], right - insetX1 + dx + kHalfTexel, top + insetY1, right - insetX2 + dx + kHalfTexel, top + insetY2,
                    right - insetX3 + dx + kHalfTexel, top + insetY3);
        float maskBottom = maskTop + maskSpanV;
        BlurVertex(&one[2], x1, viewportH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&one[2], 3, maskLeft + maskSpanU, maskBottom);
        SetBlurTaps(&one[2], right - insetX1 + dx + kHalfTexel, bottom - insetY1, right - insetX2 + dx + kHalfTexel, bottom - insetY2,
                    right - insetX3 + dx + kHalfTexel, bottom - insetY3);
        BlurVertex(&one[3], (float)g_graphicsManager.m_safeAreaLeft, viewportH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&one[3], 3, maskLeft, maskBottom);
        SetBlurTaps(&one[3], insetX1 + dx + kHalfTexel, bottom - insetY1, insetX2 + dx + kHalfTexel, bottom - insetY2,
                    insetX3 + dx + kHalfTexel, bottom - insetY3);
    } else {
        // The top half, whose mask coordinate is 0.5 from top to bottom.
        BlurVertex(&topQuad[0], (float)g_graphicsManager.m_safeAreaLeft, (float)g_graphicsManager.m_safeAreaTop + viewportY, diffuse);
        maskSpanU = 1.0f / maskWidth;
        maskLeft = 0.5f - (left + maskSpanU) * rec->centreX;
        SetBlurTap(&topQuad[0], 3, maskLeft, 0.5f);
        SetBlurTaps(&topQuad[0], insetX1 + dx + kHalfTexel, top + insetY1, insetX2 + dx + kHalfTexel, top + insetY2,
                    insetX3 + dx + kHalfTexel, top + insetY3);
        x1 = (float)g_graphicsManager.m_displayWidth - (float)g_graphicsManager.m_safeAreaRight;
        BlurVertex(&topQuad[1], x1, (float)g_graphicsManager.m_safeAreaTop + viewportY, diffuse);
        SetBlurTap(&topQuad[1], 3, maskLeft + maskSpanU, 0.5f);
        SetBlurTaps(&topQuad[1], right - insetX1 + dx + kHalfTexel, top + insetY1, right - insetX2 + dx + kHalfTexel, top + insetY2,
                    right - insetX3 + dx + kHalfTexel, top + insetY3);
        BlurVertex(&topQuad[2], x1, ymid, diffuse);
        SetBlurTap(&topQuad[2], 3, maskLeft + maskSpanU, 0.5f);
        SetBlurTaps(&topQuad[2], right - insetX1 + dx + kHalfTexel, middle, right - insetX2 + dx + kHalfTexel, middle,
                    right - insetX3 + dx + kHalfTexel, middle);
        BlurVertex(&topQuad[3], (float)g_graphicsManager.m_safeAreaLeft, ymid, diffuse);
        SetBlurTap(&topQuad[3], 3, maskLeft, 0.5f);
        SetBlurTaps(&topQuad[3], insetX1 + dx + kHalfTexel, middle, insetX2 + dx + kHalfTexel, middle, insetX3 + dx + kHalfTexel, middle);
        // The bottom half.
        BlurVertex(&bottomQuad[0], (float)g_graphicsManager.m_safeAreaLeft, ymid, diffuse);
        SetBlurTap(&bottomQuad[0], 3, maskLeft, 0.5f);
        SetBlurTaps(&bottomQuad[0], insetX1 + dx + kHalfTexel, middle, insetX2 + dx + kHalfTexel, middle,
                    insetX3 + dx + kHalfTexel, middle);
        BlurVertex(&bottomQuad[1], x1, ymid, diffuse);
        SetBlurTap(&bottomQuad[1], 3, maskLeft + maskSpanU, 0.5f);
        SetBlurTaps(&bottomQuad[1], right - insetX1 + dx + kHalfTexel, middle, right - insetX2 + dx + kHalfTexel, middle,
                    right - insetX3 + dx + kHalfTexel, middle);
        BlurVertex(&bottomQuad[2], x1, viewportH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        bottomQuad[2].t[3][0] = maskLeft + maskSpanU;       // the game works out the v terms after this store (0x4283B)
        float maskSpanV = 1.0f / maskHeight;
        float maskTop = 0.5f - rec->centreY * maskSpanV;
        float maskBottom = maskTop + maskSpanV;
        bottomQuad[2].t[3][1] = maskBottom;
        SetBlurTaps(&bottomQuad[2], right - insetX1 + dx + kHalfTexel, bottom - insetY1,
                    right - insetX2 + dx + kHalfTexel, bottom - insetY2, right - insetX3 + dx + kHalfTexel, bottom - insetY3);
        BlurVertex(&bottomQuad[3], (float)g_graphicsManager.m_safeAreaLeft, viewportH - (float)g_graphicsManager.m_safeAreaTop, diffuse);
        SetBlurTap(&bottomQuad[3], 3, maskLeft, maskBottom);
        SetBlurTaps(&bottomQuad[3], insetX1 + dx + kHalfTexel, bottom - insetY1, insetX2 + dx + kHalfTexel, bottom - insetY2,
                    insetX3 + dx + kHalfTexel, bottom - insetY3);
    }
    // Blended over the back buffer: the first pass's picture in three stages, the mask in the fourth.
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    float constant0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    float constant1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, constant0, 1);
    D3DDevice_SetPixelShaderConstant(1, constant1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    g_rwXbStageTexture[0] = g_graphicsManager.m_blurSurfaces[1];
    g_rwXbStageTexture[1] = g_graphicsManager.m_blurSurfaces[1];
    g_rwXbStageTexture[2] = g_graphicsManager.m_blurSurfaces[1];
    g_rwXbStageTexture[3] = rec->mask;
    if (rec->oneQuad) {
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)topQuad, sizeof(SScreenBlurVertex));
        RwXbDrawWithState(D3DPT_QUADLIST, 4, (int)bottomQuad, sizeof(SScreenBlurVertex));
    }
    EndScreenBlurStates();
}

// FUNCTION: 0x00042ad0 DrawSpeedBlur
// Runs the two passes of the speed blur, unless they are switched off or two players share the screen (g_splitScreenStage).
void DrawSpeedBlur(SBlurView *rec)
{
    if (g_graphicsManager.m_screenBlurOn && g_session != &g_splitScreenStage) {
        SpeedBlurPassA(rec);
        SpeedBlurPassB(rec);
    }
}

