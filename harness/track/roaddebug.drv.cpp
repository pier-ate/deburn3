// Harness driver for src/track/roaddebug.cpp. The only caller is CAppState::DrawDebug (0x13FB0, call at 0x1401E).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /d2:"-inlT56 -inlfcsw20"
// The CRGBA::Set copy is out of line in the game (this=ESI, colour=ECX); see inline_depth in the source.
#include <xtl.h>
#include "core/matrix.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "world/eventdata.h"
#include "ai/airoad.h"
#include "rw/rwcore.h"
#include "physics/physicsdebug.h"
#include "common/pin.h"
#include "common/conv.h"
#include "render/graphicsmgr.h"

void DrawRoadDebug();           // 0x0002C640
static void (*volatile g_opaque)();
static volatile int g_sink;


extern "C" {
RwUInt32 g_rwXbRenderState[168];        // 0x0075D4A0
RwUInt32 g_rwXbRenderStateDirty[168];   // 0x0075DB80
RwUInt32 g_rwXbRenderStateList[168];    // 0x0075DE20
RwInt32  g_rwXbRenderStateNumDirty;     // 0x0075DB60
}

// Render-module callees (src/render/shadow.cpp), stand-ins with the original conventions.
void BeginSimpleDraw() { g_opaque(); }
void BindDrawTexture(void *texture) { g_sink = (int)texture + 7; g_opaque(); }
void ResetAlphaBlend() { g_sink = 6; g_opaque(); }
// h11c: 0x43EC0 DrawRibbonTriangles is an inline copy in the source (called for the picked link, expanded in the loop); what it
// calls is escaped here as in the game.
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_sink = mode + b + a + size; g_opaque(); }
PIN_FUNC(RwXbDrawWithState);
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, g_graphicsManager.m_viewProjTransposed };

void *volatile g_roadEscape[] = { &g_trafficSystem, g_roadSegs, g_trackDataTables, &g_raceState };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_sink = i;
    DrawRoadDebug();
}
