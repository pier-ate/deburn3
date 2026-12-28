// Harness driver for src/render/trackmesh.cpp (run with d3d.standins.cpp).
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
extern const float g_k395D78 = 57.29578f;   // 0x00395D78 (rdataconst.h)
#include <xtl.h>
#include "render/instancedmesh.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"
#include "cg1/twod.h"
#include "world/environment.h"
#include "game/gameobj.h"
#include "rw/rwcore.h"
#include "core/conv.h"
#include "common/align.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170
extern D3DResource *g_blurPassResource;                  // 0x004A1D10
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBoundTexture
void *volatile g_pinStates[] = { &g_graphicsManager, &g_blurPassResource, &g_environment };
extern CInstancedMesh g_instancedMesh;             // 0x00549E50
SMeshBox *g_box;
C2DTexture *g_2dBoundTexture;           // 0x0075DB70
// 0x00549E08
CEnvironment g_environment;             // 0x0060E040
int *g_typeB;
class CViewCamera;
void *volatile g_viewEscape[] = { &g_graphicsManager.m_currentView };     // i9b: escaped, as in the whole-program link (0x393C0 12 -> 0)
static volatile unsigned g_oolSink;
static void (*volatile g_oolFp)();
static void __fastcall OolSink(int a, unsigned b) { g_oolSink = a + b; g_oolFp(); }
void *volatile g_oolPin = (void *)&OolSink;
__declspec(noinline) void RwXbSetRenderStateOOL(unsigned state, unsigned value)   // 0x15750 (state=EAX, value=EDX)
{
    g_oolSink = state;
    OolSink(0, value);
}
static void (*volatile g_psFp)();
static volatile int g_psSink;
// 0x34E9A0 (count EAX, register ECX, data on the stack, ret 4)
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    CONV_STACK(data);
    g_psSink = count;
    g_psSink = reg;
    g_psSink = (int)data;
    g_psFp();
}
// CQuatPos::ToMatrix (0x13E50) has 17 call sites in the game (this=EAX, return slot pushed, ret 4):
// one more here keeps LTCG from specialising it for SetType's.
CQuatPos *g_quatPos;
CMatrix g_quatPosMatrix;
extern "C" __declspec(dllexport) void HarnessEntryToMatrix() { g_quatPosMatrix = g_quatPos->ToMatrix(); }
void *g_vb;
int *g_type;
float g_f[3];
bool g_rotate;
int g_mode;


extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x1AD18F, 0x1AD494 and four more call sites: plain calls.
    SetMirroredSkyPassStates();
    Render_Begin();
    SetWaterPassStates();
    ResetWaterPassStates();
    // 0x1ACEA9: mov eax, 0x549E50 (box in ECX)
    g_instancedMesh.SetBox(*g_box);
    // 0x1ADC76: mov edi, 0x549E50; vb in EAX, mode in ECX (0), rotate in BL, five pushes.
    // 0x1AD41E: this=EAX, type in ESI
    g_instancedMesh.SetTypeB(g_typeB);
    // 0x1AD059 / 0x1AD0C8 / 0x1AD59A: this=EAX, type in ESI
    g_instancedMesh.SetType(g_typeB);
    g_instancedMesh.Setup(g_vb, 0, *g_box, g_type, g_f[0], g_f[1], g_f[2], g_rotate);
}

// The game's d3d8ltcg copy keeps the stack convention (address taken somewhere): take it here too.
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant1 };
