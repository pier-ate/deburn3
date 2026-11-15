// Shared harness extra (esc674): the REAL src/app/app_002.cpp, for CLine3D::Draw 0x14090 (and CText3D::Draw
// 0x141D0), so the debug-line callers see the callee the whole-program link gives them. The old stand-ins wrote
// a.x / b.x and looped over opaque calls: the callers kept the line's fields in memory and lost registers the real
// body leaves alone (0x2C140: 140 in the harness, 6 in ltcgfull; esc673 rule 1). The real body reads a and b,
// writes only the debug vertex buffer and its count, and reaches opaque code only on the buffer-full path.
// Include it from an extra case file `harness/<dir>/<tu>.line3d.cpp`, which must carry
//   // HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// (harness.py reads HARNESS-LINK lines from the case files only). The other functions of app_002.cpp are
// unreferenced and dropped by the link.
#ifndef HARNESS_APP_LINE3D_REAL_H
#define HARNESS_APP_LINE3D_REAL_H

#include "../../src/app/app_002.cpp"
#include "common/pin.h"

int  g_420C60, g_420C5C;                // 0x00420C60 / 0x00420C5C (queued debug vertices / capacity)
CGraphicsManager g_graphicsManager;
char g_debugVerts4A4390[0x1000];        // 0x004A4390

static void (*volatile g_l3Fp)();
static volatile int g_l3Sink;
void *volatile g_l3Escape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, &g_graphicsManager, g_debugVerts4A4390 };
// g_420C60 / g_420C5C are NOT escaped: with their address taken the body re-stores the count between the two
// vertices instead of keeping it in EBX (the game's form, and app_002's own harness MATCH).

// The buffer-full path of CLine3D::Draw (render/shadow.cpp 0x43920 / 0x43BF0 / 0x43B80 and RW's draw 0x1D7D50):
// D3D state code, opaque here as in harness/app/app_002.drv.cpp (where 0x14090 is a MATCH).
void BeginDebugDraw() { g_l3Fp(); }
void BindShadowTexture(void *texture) { g_l3Sink = (int)texture + 7; g_l3Fp(); }
void ResetAlphaBlend() { g_l3Sink = 6; g_l3Fp(); }
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_l3Sink = mode + b + a + size; g_l3Fp(); }
PIN_FUNC(RwXbDrawWithState);

#endif
