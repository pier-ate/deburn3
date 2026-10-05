// physics_003 only (not part of physics_003.render.cpp, which harness/debug/entitymgr.standins.cpp also
// includes and which defines these itself).
#include "common/pin.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (shadow.cpp SetupBlobShadow)
void *volatile g_p3gm = &g_graphicsManager;
// Callees that src/render/shadow.cpp gained in wave 4 (3dbdaab); without them this TU failed to link
// (silently 0/0 until progress.py reported build errors). Same shapes as harness/render/shadow.drv.cpp.
unsigned char g_texturedFlag;           // 0x004A1D2A
int           g_blendMode;              // 0x004A1D30
void         *g_rwBoundTexture;         // 0x0075DB70
float         g_shadowMatrix[16];       // 0x004D66F0
float         g_shadowConst[4];         // 0x004D6730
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
