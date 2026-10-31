// RwXbSetVertexShader / RwXbSetPixelShader compiled without /GL, like RenderWare in the game (plain
// cdecl, opaque to LTCG). State caches and hook are defined in render/rw.standins.cpp.
#include "rw/rwcore.h"
extern void (*g_rwHook)(RwUInt32);
extern RwUInt32 g_rwXbVertexShader, g_rwXbPixelShader;
void RwXbSetVertexShader(RwUInt32 handle) { if (g_rwXbVertexShader != handle) g_rwHook(g_rwXbVertexShader = handle); }
void RwXbSetPixelShader(RwUInt32 handle) { if (g_rwXbPixelShader != handle) g_rwHook(g_rwXbPixelShader = handle); }
