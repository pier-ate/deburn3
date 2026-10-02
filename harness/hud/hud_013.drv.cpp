// Harness driver for src/hud/hud_013.cpp (speed accessor).
#include "hud/racestate.h"

CPlayerCar g_cars[2];
CPlayerCar *volatile g_carPtr = &g_cars[0];
float g_out;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x16CE12: the car pointer in EAX, the result in XMM0.
    g_out = g_carPtr->GetSpeed() * 4.0f;
}
