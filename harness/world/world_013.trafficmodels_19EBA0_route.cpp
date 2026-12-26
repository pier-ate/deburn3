// Stand-ins for the CTrafficRoute callees of src/world/trafficmodels.cpp (0x19F3B0 SettleOnLane).
#include "world/trafficnode.h"
#include "core/conv.h"

static void (*volatile g_fpRoute)();
static volatile int g_routeSink;

// 0x1A03F0 Place is now defined in src/world/trafficmodels.cpp.
