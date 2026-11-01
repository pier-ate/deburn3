// Harness driver for src/world/world_004.cpp (0x19AAC0 CModelLight::SetColour).
// Real d3d8ltcg.lib for D3DDevice_SetVertexShaderConstant4 (RULES 17/19).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "common/conv.h"
#include "common/pin.h"
#include "core/vec4.h"
#include "vehicle/vehiclemodelset.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "../render/rw.standins.cpp"

static void (*volatile g_opaque)();
static volatile int g_sink;
CGraphicsManager g_graphicsManager;     // 0x004D6170
float g_debugQuadAlpha;                 // 0x004A1D34
float g_lightGlowUp = 5.0f;             // 0x0041A7A0
float g_lightGlowSide = 10.0f;          // 0x0041A79C
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_debugQuadAlpha
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, &g_graphicsManager };

// Render-module callees (conventions per the original; app_002.drv.cpp uses the same shapes).
void BeginDebugDraw() { g_opaque(); }
void BindShadowTexture(void *texture) { g_sink = (int)texture + 7; g_opaque(); }
void ResetAlphaBlend() { g_sink = 6; g_opaque(); }
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_sink = mode + b + a + size; g_opaque(); }
PIN_FUNC(RwXbDrawWithState);

typedef void (CModelLight::*PFN_SetColour)(int, const CVec4 *);
PIN_METHOD(CModelLight, SetColour, PFN_SetColour);      // 0x19AAC0 keeps this=ECX

extern "C" __declspec(dllexport) void HarnessEntry(CModelLight *light, int material, const CVec4 *colour)
{
    light->SetColour(material, colour);
}
