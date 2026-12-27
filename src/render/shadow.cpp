// shadow (config/tu_split.csv tu 80, 0x43350-0x43FC0, .CRT$XCU segment 74).
// Only the small state helper is decompiled so far. Not yet attempted: 0x43350, 0x43570, 0x43850,
// 0x43920 (16 callers), 0x43BF0 (texture-bind helper, texture in EAX, 18 callers), 0x43D40,
// 0x43DF0, 0x43EC0 (needs a SetVertexShaderConstant4 stand-in: register in ECX, data in EDX) and
// 0x43EF0.
// (q37x) All code reads this file's copy of the header's -3 (0x003879E4): its name for the other files.
#define krMinusThree g_k3879E4
extern const float g_k3879E4;
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 82 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants82(float r) { return r * krHalfFrame; }
#include <xtl.h>
#include <xgmath.h>
#include <xmmintrin.h>
#include <string.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "score/scoreshadow.h"
#include "physics/physicsdebug.h"       // DrawDebugTriStrip, DrawDebugLines, CDebugVertex

unsigned char g_shadowFlag = 0;                          // 0x004A1D29
unsigned char g_texturedFlag = 0;                        // 0x004A1D2A
// (dp1) Set by DrawGlobe (frontend/render/fe3d.cpp) around its textured and its grid pass; they stand between this file's flags in the game.
unsigned char g_fe_4A1D2B = 0;                           // 0x004A1D2B
unsigned char g_fe_4A1D2C = 0;                           // 0x004A1D2C
int g_blendMode = 0;                                     // 0x004A1D30
float g_debugQuadAlpha = 0.0f;                           // 0x004A1D34 (q34x: from fx/C_vt_003B122C.cpp)
extern void         *g_rwBoundTexture;  // 0x0075DB70 (the cache RW keeps of the stage-0 texture)

struct RwMatrixTag;
// out = a * b is XGMatrixMultiply 0x1CF153 (xgmath.h, stdcall; esc230: it was declared here as RwMatrixMul, a
// name with no body, so the final link called a trap). The shader-constant draw is RenderWare (0x1D7D50, cdecl).
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);

// 0x0054F064: eight 20-byte vertices of the blob-shadow quad strip (only +0/+4 are written here).
struct SShadowVert { float u, v, pad[3]; };
extern struct SShadowPosVert g_shadowVerts[];  // 0x0054F058
#define g_shadowQuad IN_OBJECT(g_shadowVerts, 0xc, SShadowVert (*)[8])  // 0x0054F064
// 0x0054F058: the same quad strip seen as eight 20-byte {x, y, z, u, v} vertices (the u/v pairs above start 12
// bytes into it). The segment-pair quad below fills the positions.
struct SShadowVec3 { float x, y, z; SShadowVec3() {} SShadowVec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct SShadowPosVert { SShadowVec3 pos; float u, v; };
extern SShadowPosVert g_shadowVerts[8];
extern DWORD       g_debugVertexShader;  // 0x00460764 (vertex shader handle/FVF of the debug lines; DWORD as radialblur.cpp, which creates it through D3DDevice_CreateVertexShader: esc350)

struct Mat16 { float f[16]; };

// FUNCTION: 0x00043350
// Blob-shadow state: shaders from the graphics manager, "blobbyshadow" texture, render/stage states,
// and the quad strip's coordinates.
void SetupBlobShadow()
{
    RwXbSetVertexShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x438));
    RwXbSetPixelShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x43C));
    g_rwBoundTexture = g_hudTextures->Find("blobbyshadow");
    RwXbSetRenderState(0x3C, 1);
    RwXbSetRenderState(0x3B, 1);
    RwXbSetRenderState(0x40, 0);
    RwXbSetRenderState(0x3E, 0x302);
    RwXbSetRenderState(0x3F, 0x303);
    RwXbSetRenderState(0x93, 0);
    RwXbSetStageState(0, 0, 2);
    RwXbSetStageState(0, 1, 2);
    g_shadowQuad[0].u = 0.0f;  g_shadowQuad[0].v = 0.0f;
    g_shadowQuad[1].u = 1.0f;  g_shadowQuad[1].v = 0.0f;
    g_shadowQuad[2].u = 0.0f;  g_shadowQuad[2].v = 0.1875f;
    g_shadowQuad[3].u = 1.0f;  g_shadowQuad[3].v = 0.1875f;
    g_shadowQuad[4].u = 0.0f;  g_shadowQuad[4].v = 0.8125f;
    g_shadowQuad[5].u = 1.0f;  g_shadowQuad[5].v = 0.8125f;
    g_shadowQuad[6].u = 0.0f;  g_shadowQuad[6].v = 1.0f;
    g_shadowQuad[7].u = 1.0f;  g_shadowQuad[7].v = 1.0f;
}

// FUNCTION: 0x00043570
// Draws the quad strip between two movement segments (x from the second segment's two ends, z from the
// first and second segments' ends, y = c) with the shadow matrix * m in shader constant 0x70.
// seg2=EAX, seg1=ECX; m and the three floats on the stack.
void ShadowDrawSegments(const CMoveSegment *seg1, const CMoveSegment *seg2, const CMatrix *m, float a, float b, float c)
{
    const CMoveSegment *s2 = seg2;
    float w = b * 0.7f;
    float k[4] = { 1.0f, 1.0f, 1.0f, w * a };
    D3DDevice_SetPixelShaderConstant(0, k, 1);
    g_shadowVerts[0].pos = SShadowVec3(seg1->to.x, c, seg1->from.z);
    g_shadowVerts[1].pos = SShadowVec3(seg1->from.x, c, seg1->from.z);
    g_shadowVerts[2].pos = SShadowVec3(seg1->to.x, c, s2->from.z);
    g_shadowVerts[3].pos = SShadowVec3(seg1->from.x, c, s2->from.z);
    g_shadowVerts[4].pos = SShadowVec3(seg1->to.x, c, s2->to.z);
    g_shadowVerts[5].pos = SShadowVec3(seg1->from.x, c, s2->to.z);
    g_shadowVerts[6].pos = SShadowVec3(seg1->to.x, c, seg1->to.z);
    g_shadowVerts[7].pos = SShadowVec3(seg1->from.x, c, seg1->to.z);
    __declspec(align(16)) float mat[16];
    *(Mat16 *)mat = *(const Mat16 *)m;
    mat[3] = 0.0f;
    mat[7] = 0.0f;
    mat[11] = 0.0f;
    mat[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)mat, (XGMATRIX *)mat, (const XGMATRIX *)g_graphicsManager.m_shadowMatrix);
    XGMatrixTranspose((XGMATRIX *)mat, (const XGMATRIX *)mat);      // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, mat);
    RwXbDrawWithState(6, 8, (int)g_shadowVerts, 0x14);
}

// FUNCTION: 0x00043850
// Normal alpha blending, with the first two stage states set to 1 (16 callers? 2 callers).
void SetAlphaBlendStages()
{
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
}

// FUNCTION: 0x00043920
// Debug-draw state (16 callers): untextured, additive-ish blend states.
void BeginDebugDraw()
{
    float one;
    RwXbSetVertexShader(g_debugVertexShader);
    RwXbSetPixelShader(0);
    RwXbSetRenderState(0x3B, 1);
    RwXbSetRenderState(0x3C, 1);
    RwXbSetRenderState(0x3D, 0);
    RwXbSetRenderState(0x3A, 0x206);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x3E, 0x302);
    RwXbSetRenderState(0x3F, 0x303);
    RwXbSetRenderState(0x93, 0);
    RwXbSetStageState(0, 0xE, 0);
    RwXbSetStageState(0, 0xF, 2);
    RwXbSetStageState(0, 0x12, 0);
    RwXbSetStageState(0, 0x13, 2);
    one = 1.0f;
    RwXbSetRenderState(0x9D, *(RwUInt32 *)&one);
    g_shadowFlag = 1;
}

// FUNCTION: 0x00043b80
// Back to normal alpha blending (16 callers across the game).
void ResetAlphaBlend()
{
    g_shadowFlag = 0;
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// (p5x: 0x43EC0 DrawShadowConst5, an inline function, stands with its only caller in track/track_002.cpp.)

// FUNCTION: 0x00043bf0
// Texture bind (texture=EAX, 18 callers): stage 0 samples it, or is switched to the neutral state.
void BindShadowTexture(void *texture)
{
    if (texture) {
        g_rwBoundTexture = texture;
        RwXbSetStageState(0, 0, 1);
        RwXbSetStageState(0, 1, 1);
        RwXbSetStageState(0, 0xC, 4);
        RwXbSetStageState(0, 0x10, 4);
        g_texturedFlag = 1;
        return;
    }
    g_rwBoundTexture = 0;
    RwXbSetStageState(0, 0xC, 2);
    RwXbSetStageState(0, 0x10, 2);
    g_texturedFlag = 0;
}

// FUNCTION: 0x00043d40
void SetBlendMode(int mode)
{
    g_blendMode = mode;
    if (--mode == 0) {
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}


// FUNCTION: 0x00043df0
// The object matrix (rotation and translation only) * the view-projection, transposed into shader
// constant 0x70, then n debug vertices as a triangle strip (mode 6). m=EAX, v and n on the stack.
// g1: one name per game function: these two were DrawShadowMatrix6 / DrawShadowMatrix2 here and
// DrawDebugTriStrip / DrawDebugLines in physics/physicsdebug.h, so the whole-program link left the
// physics debug callers (0x131A80, 0x131E30) with unresolved cdecl calls.
void DrawDebugTriStrip(const CMatrix *matrix, CDebugVertex *v, int n)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)m, (const XGMATRIX *)m, (const XGMATRIX *)g_graphicsManager.m_shadowMatrix);
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);      // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    RwXbDrawWithState(6, n, (int)v, 0x20);
}

// FUNCTION: 0x00043ef0
// The same for a line list (mode 2).
void DrawDebugLines(const CMatrix *matrix, CDebugVertex *v, int n)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)m, (const XGMATRIX *)m, (const XGMATRIX *)g_graphicsManager.m_shadowMatrix);
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);      // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    RwXbDrawWithState(2, n, (int)v, 0x20);
}
SShadowPosVert g_shadowVerts[8];                         // 0x0054F058 (q33x: from core/zerodata.cpp)
