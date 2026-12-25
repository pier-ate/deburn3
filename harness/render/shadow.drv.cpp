// Harness driver for src/render/shadow.cpp (run with shadow.rw.cpp).
// 0x13A9A etc.: plain calls with nothing live.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "core/inobject.h"
#include <xtl.h>
#include "common/conv.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"
#include "score/scoreshadow.h"
unsigned char g_shadowFlag;             // 0x004A1D29
unsigned char g_texturedFlag;           // 0x004A1D2A
int           g_blendMode;              // 0x004A1D30
void         *g_rwBoundTexture;         // 0x0075DB70
float         g_shadowMatrix[16];       // 0x004D66F0
float         g_shadowConst[4];         // 0x004D6730
CGraphicsManager g_graphicsManager;
struct SShadowVec3 { float x, y, z; SShadowVec3() {} SShadowVec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct SShadowPosVert { SShadowVec3 pos; float u, v; };
SShadowPosVert g_shadowVerts[8];       // 0x0054F058
struct SShadowVert { float u, v, pad[3]; };
extern struct SShadowPosVert g_shadowVerts[];  // 0x0054F058
#define g_shadowQuad IN_OBJECT(g_shadowVerts, 0xc, SShadowVert (*)[8])  // 0x0054F064
unsigned int  g_debugVertexShader;      // 0x00460764 (RwUInt32 as src/render/shadow.cpp declares it; esc350: unsigned long left it unresolved)
void SetupBlobShadow();
void BeginDebugDraw();
void ResetAlphaBlend();
void SetAlphaBlendStages();
void SetBlendMode(int mode);
static CMoveSegment g_seg2, g_seg1;
static CMatrix g_segM;
void DrawShadowConst5(int a, int b);
void BindShadowTexture(void *texture);
struct CDebugVertex;
void DrawDebugTriStrip(const CMatrix *m, CDebugVertex *v, int n);
void DrawDebugLines(const CMatrix *m, CDebugVertex *v, int n);
static void (*volatile g_fp)();
static volatile int g_sink;
void *volatile g_shadowEscape[] = { &g_graphicsManager, g_shadowQuad, g_shadowVerts, &g_debugVertexShader };
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4 };

// 0x1CF153 XGMatrixMultiply comes from the real xgraphicsltcg.lib (esc230: shadow.cpp called it RwMatrixMul).
// 0x1D7D50 RW draw (cdecl, outside LTCG)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b)
{
    g_fp();
    SetupBlobShadow();         // 0x19A473
    BeginDebugDraw();
    ResetAlphaBlend();
    g_fp();
    ShadowDrawSegments(&g_seg1, &g_seg2, &g_segM, 1.0f, 1.0f, 0.0f);   // 0x19A565
    SetAlphaBlendStages();     // 0x19A56D
    SetBlendMode(a);           // 0x1ACD4D: eax = mode
    DrawShadowConst5(a, b);    // 0x2C9E2
    BindShadowTexture((void *)a);
    BindShadowTexture(0);
    DrawDebugTriStrip((const CMatrix *)g_shadowMatrix, (CDebugVertex *)a, b);
    DrawDebugLines((const CMatrix *)(g_shadowConst ? g_shadowMatrix : g_shadowMatrix + 1), (CDebugVertex *)b, a);
}
