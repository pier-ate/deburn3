// Stand-ins for RenderWare (not LTCG code: plain cdecl, opaque) and the RW Xbox driver's state
// caches, shared by the render harness drivers.
#include "rw/rwcore.h"
#include "common/pin.h"

extern "C" {
RwUInt32 g_rwXbRenderState[168];
RwUInt32 g_rwXbRenderStateDirty[168];
RwUInt32 g_rwXbRenderStateList[168];
RwInt32  g_rwXbRenderStateNumDirty;
RwUInt32 g_rwXbStageState[34][4];
RwUInt32 g_rwXbStageStateDirty[32][4];
RwUInt32 g_rwXbStageStateList[106][4];
RwInt32  g_rwXbStageStateNumDirty[4];
void    *g_rwXbStageTexture[4];
}

// RW is not LTCG code: its globals are opaque to the optimiser.
void *volatile g_pinRw[] = { g_rwXbRenderState, g_rwXbRenderStateDirty, g_rwXbRenderStateList,
                             &g_rwXbRenderStateNumDirty, g_rwXbStageState, g_rwXbStageStateDirty,
                             g_rwXbStageStateList, g_rwXbStageStateNumDirty, g_rwXbStageTexture };

void (*g_rwHook)(RwUInt32);
RwReal (*g_rwLenHook)(const RwV3d *);
extern "C" RwReal RwV3dLength(const RwV3d *in) { return g_rwLenHook(in); }
RwUInt32 g_rwXbVertexShader, g_rwXbPixelShader;       // 0x0041AAB8, 0x0041AABC
#ifndef RW_STANDINS_NATIVE_SHADERS     // defined: the driver links native (.nogl) copies instead
void RwXbSetVertexShader(RwUInt32 handle) { if (g_rwXbVertexShader != handle) g_rwHook(g_rwXbVertexShader = handle); }
void RwXbSetPixelShader(RwUInt32 handle) { if (g_rwXbPixelShader != handle) g_rwHook(g_rwXbPixelShader = handle); }
#endif
void RwXbFlushRenderStates() { for (int i = 0; i < g_rwXbRenderStateNumDirty; i++) g_rwHook(g_rwXbRenderStateList[i]); }
PIN_FUNC(RwV3dLength);
PIN_FUNC(RwXbFlushRenderStates);
#ifndef RW_STANDINS_NATIVE_SHADERS
PIN_FUNC(RwXbSetVertexShader);
PIN_FUNC(RwXbSetPixelShader);
#endif
