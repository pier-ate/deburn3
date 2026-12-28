// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/eventcars.cpp.
#include "game/eventrequest.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "core/random.h"
#include "frontend/randomunlock.h"

const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };

// 0x158A60 (camera/cartables).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

CEventRequest g_eventRequest;           // 0x00463AF0

// 0x66490: mov eax, cls; push eax; mov esi, 0x463af0; call
extern "C" __declspec(dllexport) void HarnessEntry(int cls)
{
    g_eventRequest.PickRandomCars(cls);
    g_eventRequest.PickRandomCars(5);
}
void *volatile g_escape[] = { &g_feRandom, &g_vehicleList, &g_eventRequest };
