// Harness driver for src/track/track_002.cpp. The only caller is CAppState::DrawDebug (0x13FB0, call at 0x1401E).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /d2:"-inlT56 -inlfcsw20"
// The CRGBA::Set copy is out of line in the game (this=ESI, colour=ECX); see inline_depth in the source.
#include <xtl.h>
#include "core/matrix.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "world/worldenv.h"
#include "ai/airoad.h"
#include "rw/rwcore.h"
#include "physics/physicsdebug.h"
#include "common/pin.h"
#include "common/conv.h"

void DrawTrafficDebug2C640();           // 0x0002C640
static void (*volatile g_opaque)();
static volatile int g_sink;

CB3TrafficSystem g_trafficSystem;           // 0x006137E0
unsigned char g_trafficFrozen;          // 0x00649B97
CRaceState    g_raceState;              // 0x0073A184
CRoadSeg      g_roadSegs[256];          // 0x0060EA2C
int           g_pickupState[10];        // 0x0073A164

extern "C" {
RwUInt32 g_rwXbRenderState[168];        // 0x0075D4A0
RwUInt32 g_rwXbRenderStateDirty[168];   // 0x0075DB80
RwUInt32 g_rwXbRenderStateList[168];    // 0x0075DE20
RwInt32  g_rwXbRenderStateNumDirty;     // 0x0075DB60
}

// Render-module callees (src/render/shadow.cpp), stand-ins with the original conventions.
void BeginDebugDraw() { g_opaque(); }
void BindShadowTexture(void *texture) { g_sink = (int)texture + 7; g_opaque(); }
void ResetAlphaBlend() { g_sink = 6; g_opaque(); }
// h11c: 0x43EC0 DrawShadowConst5 is an inline copy in the source (called for the picked link, expanded in the loop); what it
// calls is escaped here as in the game.
float g_shadowConst[4];                 // 0x004D6730
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_sink = mode + b + a + size; g_opaque(); }
PIN_FUNC(RwXbDrawWithState);
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, g_shadowConst };

void *volatile g_roadEscape[] = { &g_trafficSystem, g_roadSegs, g_pickupState, &g_raceState };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_sink = i;
    DrawTrafficDebug2C640();
}
