// RwXbSetVertexShader / RwXbSetPixelShader compiled without /GL, like RenderWare in the game (plain
// cdecl, opaque to LTCG). State caches and hook are defined in render/rw.standins.cpp.
#include "rw/rwcore.h"
extern void (*g_rwHook)(RwUInt32);
extern RwUInt32 g_rwXbVertexShader, g_rwXbPixelShader;
void RwXbSetVertexShader(RwUInt32 handle) { if (g_rwXbVertexShader != handle) g_rwHook(g_rwXbVertexShader = handle); }
void RwXbSetPixelShader(RwUInt32 handle) { if (g_rwXbPixelShader != handle) g_rwHook(g_rwXbPixelShader = handle); }
extern int g_rsCount;
static void (*volatile g_rwDrawHook)();
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_rsCount += mode + b + a + size; g_rwDrawHook(); }
