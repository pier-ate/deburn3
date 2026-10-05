// Harness driver for src/render/render_009.cpp (run with d3d.standins.cpp).
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include <xtl.h>
#include "render/lightvolume.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"
#include "cg1/twod.h"
#include "world/environment.h"
#include "game/gameobj.h"
#include "rw/rwcore.h"
#include "core/conv.h"
#include "common/align.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170
D3DResource *g_4A1D10;                  // 0x004A1D10
void *volatile g_pinStates[] = { &g_graphicsManager, &g_4A1D10, &g_environment, &g_2dBoundTexture };
CLightVolume g_lightVolume;             // 0x00549E50
CLightBox *g_box;
float g_worldTime;
DWORD g_rsDefault93;                    // 0x004D6B34
C2DTexture *g_2dBoundTexture;           // 0x0075DB70
float g_549E08;                         // 0x00549E08
int g_texAnimPhase;                     // 0x004D6660
CEnvironment g_environment;             // 0x0060E040
int *g_typeB;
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
    ALIGN_NEED();
    g_psSink = count;
    g_psSink = reg;
    g_psSink = (int)data;
    g_psFp();
}
void *g_vb;
int *g_type;
float g_f[3];
bool g_rotate;
int g_mode;

// 0x393C0 stand-in: this in EAX (used first), type in ESI (used twice after a call, never written).
static void (*volatile g_typeHook)(int);
void CLightVolume::SetType(int *t)
{
    this->type = t;
    g_typeHook(0);
    g_typeHook(*t);
    g_typeHook(t[1]);
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x1AD18F, 0x1AD494 and four more call sites: plain calls.
    SetBlurPassStates();
    Render_Begin();
    SetTrailPassStates();
    ResetBlurPassStates();
    // 0x1ACEA9: mov eax, 0x549E50 (box in ECX)
    g_lightVolume.SetBox(*g_box);
    // 0x1ADC76: mov edi, 0x549E50; vb in EAX, mode in ECX (0), rotate in BL, five pushes.
    // 0x1AD41E: this=EAX, type in ESI
    g_lightVolume.SetTypeB(g_typeB);
    g_lightVolume.Setup(g_vb, 0, *g_box, g_type, g_f[0], g_f[1], g_f[2], g_rotate);
}

// The game's d3d8ltcg copy keeps the stack convention (address taken somewhere): take it here too.
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant1 };
