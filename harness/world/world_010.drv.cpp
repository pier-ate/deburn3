// Harness driver for src/world/world_010.cpp.
#include "world/trafficaxle.h"

volatile int g_followSink;

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficAxle *axle, CVec4 *target)
{
    // 0x1A7DE8: lea eax,[edi+0x60]; push eax; mov esi,edi; call
    axle->Follow(target);
    axle[1].Follow(target);
}
