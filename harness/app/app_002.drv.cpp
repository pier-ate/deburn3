// Harness driver for src/app/app_002.cpp.
// Real d3d8ltcg.lib for D3DDevice_SetVertexShaderConstant4 (RULES 17/19).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "app/appstate.h"
#include "common/conv.h"
#include "common/pin.h"
#include "vehicle/debugdisplay.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"

bool g_reqPauseOn, g_reqPause, g_reqPauseHold, g_reqPauseState, g_reqPauseOff, g_reqShow;
int  g_420C60, g_420C5C;
AppCallback g_appCallback;
CAppState g_app;                        // 0x004A4B90

static void (*volatile g_opaque)();
static volatile int g_sink;
CTrafficWorld g_trafficWorld;
CGraphicsManager g_graphicsManager;
char g_debugVerts4A4390[0x1000];
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, &g_trafficWorld, &g_graphicsManager, g_debugVerts4A4390 };
// Debug passes called by 0x13FB0 (stand-ins; conventions per the original).
void CDebugDisplay::DrawSkeletons() { CONV_STACK_THIS(); g_sink = (int)this; g_opaque(); }
void CDebugDisplay::DrawCollisionTris() { CONV_STACK_THIS(); g_sink = (int)this + 1; g_opaque(); }
void CDebugDisplay::DrawHulls() { CONV_STACK_THIS(); g_sink = (int)this + 2; g_opaque(); }
void DrawEntityBoxes() { g_sink = 3; g_opaque(); }
void DrawDebugDisplay116CB0(CDebugDisplay *d) { g_sink = (int)d; g_opaque(); }
void DrawTrafficDebug2C640() { g_sink = 4; g_opaque(); }
void DrawNearTrafficBounds() { g_sink = 5; g_opaque(); }
void BeginDebugDraw() { g_opaque(); }
void BindShadowTexture(void *texture) { g_sink = (int)texture + 7; g_opaque(); }
void ResetAlphaBlend() { g_sink = 6; g_opaque(); }
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_sink = mode + b + a + size; g_opaque(); }
PIN_FUNC(RwXbDrawWithState);
void ResetDebugDisplay(CDebugDisplay *d) { g_sink = (int)d; g_opaque(); }
void AppCallback14470() { g_opaque(); }

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 2)
        g_app.DrawDebug();              // 0x1AE5A5: mov edi,0x4A4B90
    else if (i)
        g_app.Init();                   // 0x15C56: mov esi,0x4A4B90
    else
        ApplyPauseRequests(&g_app);     // 0x16623: mov eax,0x4A4B90
}
