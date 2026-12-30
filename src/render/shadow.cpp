// The simple shadow under a car (one texture on a strip), and the drawing of plain lines and triangles.
// The other files read this file's copy of the header's -3 (0x003879E4) under the name kMinusThree.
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
#include "render/carshadow.h"
#include "physics/physicsdebug.h"       // DrawTriStrip, DrawLines, CDebugVertex

unsigned char g_debugDrawOn = 0;                          // 0x004A1D29
unsigned char g_texturedFlag = 0;                        // 0x004A1D2A
// The next two are set by DrawGlobe (frontend/render/fe3d.cpp) around its textured and its grid pass.
unsigned char g_globeTexturedPass = 0;                           // 0x004A1D2B
unsigned char g_globeGridPass = 0;                           // 0x004A1D2C
int g_blendMode = 0;                                     // 0x004A1D30 SetBlendMode's last mode; nothing reads it
float g_debugQuadAlpha = 0.0f;                           // 0x004A1D34 set before the markers are drawn; nothing reads it
extern void         *g_rwBoundTexture;  // 0x0075DB70 (the cache RW keeps of the stage-0 texture)

struct RwMatrixTag;
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (RenderWare)

// 0x0054F064: eight 20-byte vertices of the blob-shadow quad strip (only +0/+4 are written here).
struct SShadowVert { float u, v, pad[3]; };
extern struct SShadowPosVert g_shadowVerts[];  // 0x0054F058
#define g_shadowQuad IN_OBJECT(g_shadowVerts, 0xc, SShadowVert (*)[8])  // 0x0054F064
// 0x0054F058: the same quad strip seen as eight 20-byte {x, y, z, u, v} vertices (the u/v pairs above start 12
// bytes into it). The segment-pair quad below fills the positions.
struct SShadowVec3 { float x, y, z; SShadowVec3() {} SShadowVec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct SShadowPosVert { SShadowVec3 pos; float u, v; };
extern SShadowPosVert g_shadowVerts[8];
extern DWORD       g_debugVertexShader;  // 0x00460764 (the debug lines' vertex shader, created in viewsetup.cpp)

// A matrix, copied as 16 plain values.
struct Mat16 { float f[16]; };

// FUNCTION: 0x00043350
// Blob-shadow state: shaders from the graphics manager, "blobbyshadow" texture, render/stage states,
// and the quad strip's coordinates.
void SetupBlobShadow()
{
    RwXbSetVertexShader(g_graphicsManager.m_blobShadowVS);
    RwXbSetPixelShader(g_graphicsManager.m_blobShadowPS);
    g_rwBoundTexture = g_hudTextures->Find("blobbyshadow");
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_MIRROR);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_MIRROR);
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
// Draws the shadow as three quads in a row (x from the first segment's two ends; z from its ends for the outer edges and from
// the second segment's for the inner two; y = the height), with m * the view-projection in shader constant 0x70.
// alpha * darkness * 0.7 = how dark it is.
void ShadowDrawSegments(const CMoveSegment *seg1, const CMoveSegment *seg2, const CMatrix *m, float alpha, float darkness, float height)
{
    const CMoveSegment *s2 = seg2;
    float w = darkness * 0.7f;
    float k[4] = { 1.0f, 1.0f, 1.0f, w * alpha };
    D3DDevice_SetPixelShaderConstant(0, k, 1);
    g_shadowVerts[0].pos = SShadowVec3(seg1->to.x, height, seg1->from.z);
    g_shadowVerts[1].pos = SShadowVec3(seg1->from.x, height, seg1->from.z);
    g_shadowVerts[2].pos = SShadowVec3(seg1->to.x, height, s2->from.z);
    g_shadowVerts[3].pos = SShadowVec3(seg1->from.x, height, s2->from.z);
    g_shadowVerts[4].pos = SShadowVec3(seg1->to.x, height, s2->to.z);
    g_shadowVerts[5].pos = SShadowVec3(seg1->from.x, height, s2->to.z);
    g_shadowVerts[6].pos = SShadowVec3(seg1->to.x, height, seg1->to.z);
    g_shadowVerts[7].pos = SShadowVec3(seg1->from.x, height, seg1->to.z);
    __declspec(align(16)) float mat[16];
    *(Mat16 *)mat = *(const Mat16 *)m;
    mat[3] = 0.0f;
    mat[7] = 0.0f;
    mat[11] = 0.0f;
    mat[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)mat, (XGMATRIX *)mat, (const XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
    XGMatrixTranspose((XGMATRIX *)mat, (const XGMATRIX *)mat);
    D3DDevice_SetVertexShaderConstant4(0x70, mat);
    RwXbDrawWithState(D3DPT_TRIANGLESTRIP, 8, (int)g_shadowVerts, 0x14);
}

// FUNCTION: 0x00043850
// After the shadows: normal alpha blending, and the texture wraps again in both directions (SetupBlobShadow mirrors it).
void SetAlphaBlendStages()
{
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
}

// FUNCTION: 0x00043920
// Render states for the lines and triangles of DrawLines and DrawTriStrip: alpha blending; BindDrawTexture then says
// whether they have a texture. The finished game draws with it the markers, the pickups and ramps of the crash events and the globe;
// the other callers are debug displays.
void BeginSimpleDraw()
{
    float one;
    RwXbSetVertexShader(g_debugVertexShader);
    RwXbSetPixelShader(0);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHAREF, 0);
    RwXbSetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    one = 1.0f;
    RwXbSetRenderState(D3DRS_LINEWIDTH, *(RwUInt32 *)&one);
    g_debugDrawOn = 1;
}

// FUNCTION: 0x00043b80
// The end of what BeginSimpleDraw starts: back to normal alpha blending.
void ResetAlphaBlend()
{
    g_debugDrawOn = 0;
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// FUNCTION: 0x00043bf0
// Texture bind: stage 0 multiplies the vertices' colour by it, or without one shows the colour alone.
void BindDrawTexture(void *texture)
{
    if (texture) {
        g_rwBoundTexture = texture;
        RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
        RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
        RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_texturedFlag = 1;
        return;
    }
    g_rwBoundTexture = 0;
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_texturedFlag = 0;
}

// Every mode ends in normal alpha blending; the mode is only remembered. The only caller (entitymgr.cpp) gives 0; what 1, which
// sets the same states twice, stood for is not known.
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
// constant 0x70, then n debug vertices as a triangle strip.
void DrawTriStrip(const CMatrix *matrix, CDebugVertex *v, int n)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)m, (const XGMATRIX *)m, (const XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    RwXbDrawWithState(D3DPT_TRIANGLESTRIP, n, (int)v, 0x20);
}

// FUNCTION: 0x00043ef0
// The same for a line list.
void DrawLines(const CMatrix *matrix, CDebugVertex *v, int n)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    XGMatrixMultiply((XGMATRIX *)m, (const XGMATRIX *)m, (const XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    RwXbDrawWithState(D3DPT_LINELIST, n, (int)v, 0x20);
}
SShadowPosVert g_shadowVerts[8];                         // 0x0054F058
