// score_007 extra (esc673): the REAL render/shadow.cpp bodies, so that ShadowDrawSegments 0x43570 and
// SetAlphaBlendStages 0x43850 treat score_007's callers as the whole-program link does. The old stand-in stored
// its pointer arguments into a global: the callers' segment and matrix locals escaped and load hoisting across
// their stores was blocked (0x19A7C0 scored 27 in the harness while matching in ltcgfull; esc672 rule 7).
// The real body only reads through seg1/seg2/m.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "../render/rw.standins.cpp"
#include "../../src/render/shadow.cpp"
#include "common/pin.h"

unsigned char g_shadowFlag;             // 0x004A1D29
unsigned char g_texturedFlag;           // 0x004A1D2A
int           g_blendMode;              // 0x004A1D30
void         *g_rwBoundTexture;         // 0x0075DB70
float         g_shadowMatrix[16];       // 0x004D66F0
float         g_shadowConst[4];         // 0x004D6730
SShadowPosVert g_shadowVerts[8];        // 0x0054F058
SShadowVert   g_shadowQuad[8];          // 0x0054F064
DWORD         g_debugVertexShader;      // 0x00460764
CTexDict     *g_hudTextures;            // 0x004D1FE0
static void (*volatile g_s7Fp)();
static volatile int g_s7Sink;
void *volatile g_s7ShadowEscape[] = { g_shadowQuad, g_shadowVerts, &g_debugVertexShader, g_shadowMatrix, g_shadowConst,
                                      &g_hudTextures, &g_rwBoundTexture, &g_blendMode, &g_texturedFlag, &g_shadowFlag };
void *volatile g_s7D3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4 };

// 0x2DDF0 (track_006): opaque here, only SetupBlobShadow calls it.
CTexture *CTexDict::Find(const char *name) { g_s7Sink = (int)name; g_s7Fp(); return 0; }

// 0x1D7D50 RW draw (cdecl, outside LTCG).
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_s7Sink = mode + b + a + size;
    g_s7Fp();
}
PIN_FUNC(RwXbDrawWithState);
