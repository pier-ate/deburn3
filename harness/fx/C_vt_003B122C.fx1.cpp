// Stand-ins for CModelFx1::Update (0x17CBB0, src/fx/C_vt_003B122C.cpp): the debug-draw helpers of render/shadow.cpp
// (real bodies), the RW state caches, the shader-constant / RwXbDrawWithState stand-ins (physics_003) and
// CQuatPos::ToMatrix (real, app_001).
// Stand-ins for physics_003: the RW Xbox state caches, the real ResetAlphaBlend (render/shadow.cpp)
// and the render module's immediate-mode helpers (0x43920, 0x43BF0, 0x43DF0, 0x43EF0).
#include "../render/rw.standins.cpp"
#include "../../src/render/shadow.cpp"
#include "physics/physicsdebug.h"
#include "common/conv.h"
extern unsigned char g_shadowFlag;
static void (*volatile g_p3Fp)();
static void *volatile g_p3Sink;

// 0x43920 BeginDebugDraw and 0x43350 SetupBlobShadow: the real ones, from shadow.cpp above (p267).
SShadowPosVert g_shadowVerts[8];        // 0x0054F058 (the same strip as {x,y,z,u,v}; ShadowDrawSegments 0x43570)
DWORD         g_debugVertexShader;      // 0x00460764 (DWORD as shadow.cpp/radialblur.cpp declare it: esc350; esc355)
CTexture *CTexDict::Find(const char *name) { g_p3Sink = (void *)name; g_p3Fp(); return 0; }

// 0x43BF0 BindShadowTexture (texture in EAX): the real one, from shadow.cpp above.

// 0x43DF0 DrawDebugTriStrip / 0x43EF0 DrawDebugLines (matrix in EAX, vertices and count on the
// stack, caller-pop): the real ones, from shadow.cpp above (g1: they had other names there).

// 0x128D40 (physics_002): this=ECX, part=EAX, out on the stack, ret 4.
static volatile int g_p3Int;
struct CP3Touch { void Touch(); };
void CP3Touch::Touch() { g_p3Sink = this; g_p3Fp(); }
typedef void (CP3Touch::*PFN_CP3Touch)();
PFN_CP3Touch volatile g_pinP3Touch = &CP3Touch::Touch;

void CPhysicsDebug::GetBox(int part, CDebugBox *out)
{
    CONV_STACK(out);
    g_p3Int = part;
    ((CP3Touch *)this)->Touch();
    out->min.x = (float)g_p3Int;
    g_p3Fp();
    out->max.x = (float)g_p3Int;
}

// physics_003 only (not part of physics_003.render.cpp, which harness/debug/entitymgr.standins.cpp also
// includes and which defines these itself).
#include "common/pin.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (shadow.cpp SetupBlobShadow)
void *volatile g_p3gm = &g_graphicsManager;
extern unsigned char g_texturedFlag;
extern int g_blendMode;
void         *g_rwBoundTexture;         // 0x0075DB70
static void (*volatile g_p3fp)();
static volatile int g_p3sink;
static void __fastcall P3ConstSink(int a, const void *b) { g_p3sink = a + (int)b; }
PIN_FUNC(P3ConstSink);
void SetVSConstant4(int reg, const void *data)
{
    P3ConstSink(reg, data);
    g_p3fp();
}
extern "C" void __stdcall RwMatrixMul(void *out, const void *a, const void *b)
{
    g_p3sink = (int)out + (int)a + (int)b;
    g_p3fp();
}
PIN_FUNC(RwMatrixMul);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_p3sink = mode + b + a + size;
    g_p3fp();
}
PIN_FUNC(RwXbDrawWithState);
// shadow.cpp calls the real d3d8ltcg/xgraphicsltcg APIs; these TUs do not link them, so stand in.
#include <xtl.h>
#include <xgmath.h>
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data) { SetVSConstant4(reg, data); }
XGMATRIX *WINAPI XGMatrixTranspose(XGMATRIX *out, CONST XGMATRIX *in) { g_p3sink = (int)out + (int)in; g_p3fp(); return out; }
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count) { g_p3sink = reg + (int)data + count; g_p3fp(); }
XGMATRIX *WINAPI XGMatrixMultiply(XGMATRIX *out, CONST XGMATRIX *a, CONST XGMATRIX *b) { g_p3sink = (int)out + (int)a + (int)b; g_p3fp(); return out; }
#include "../assets/assets_004.app001.cpp"
#include "race/playerflow.h"

// g_playerFlows (0x004CFB20) as raw storage: CPlayerFlow is polymorphic.
extern "C" __declspec(align(16)) char g_playerFlowsStorage[2 * 0xC50];
__declspec(align(16)) char g_playerFlowsStorage[2 * 0xC50];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
CVec4 g_fxModelExtent;                  // 0x00415EC0
CVec4 g_fxModelColour;                  // 0x00415EF0
CVec4 g_fxModel2Colour;                 // 0x00416010
struct SModelFxUV { float u, v; };     // as in src/fx/C_vt_003B122C.cpp
extern SModelFxUV g_fxModelUV[];              // 0x00415ED0
extern SModelFxUV g_fxModelUV2;                // 0x004A3ED0
extern float g_debugQuadAlpha;                 // 0x004A1D34
