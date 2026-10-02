// Harness driver for src/score/score_003.cpp.
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"

CgsID g_trafficCarIds[254];             // 0x00647B70
extern const int g_trafficNameText[40] = { 1 };
static void (*volatile g_lib)();
volatile int g_sink;
int CarNameText(const CCarEntity *car);

// 0x158AD0 (camera_005): cdecl.
int FindTrafficIndex(CgsID id) { g_sink = (int)id; g_lib(); return g_sink; }
void *volatile harness_pin = (void *)&FindTrafficIndex;

// 0x17a738: mov ecx,[esi]; call
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity **car)
{
    g_sink = CarNameText(*car);
}
