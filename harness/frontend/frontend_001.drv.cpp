// Harness driver for src/frontend/frontend_001.cpp.
#include "frontend/eventcars.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "core/random.h"
#include "frontend/randomunlock.h"

bool    g_carUnlocked[0x162];           // 0x0044CFC8
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };

// 0x158A60 (camera_005).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

CEventCars g_eventCars;                 // 0x00463AF0

// 0x66490: mov eax, cls; push eax; mov esi, 0x463af0; call
extern "C" __declspec(dllexport) void HarnessEntry(int cls)
{
    g_eventCars.PickRandomCars(cls);
    g_eventCars.PickRandomCars(5);
}
void *volatile g_escape[] = { &g_feRandom, &g_vehicleList, &g_eventCars, g_carUnlocked };
