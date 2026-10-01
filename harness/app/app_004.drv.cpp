// Harness driver for src/app/app_004.cpp: call sites shaped like the originals.
#include "game/input.h"

volatile float g_timeNow;               // 0x004AE200 (timer TU)

struct CCarInput { char pad[0x1404]; float brake, steerX, steerY; };
CCarInput g_car;

// 0x1185bc: mov eax,ebx; call SteerX (0x20E70); store; call Axis0 (0x20F50); store.
// SteerX is another TU's function with the same body shape, so a copy stands in for it.
float SteerXStandIn(CPad *pad)
{
    float right = pad->Value(3);
    float left = pad->Value(2);
    float stick = pad->Value(24);
    float v = right - left + stick;
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}

extern "C" __declspec(dllexport) void HarnessEntry(CPad *pad, float b)
{
    if (b > 1.0f)
        b = 1.0f;
    g_car.brake = b;
    g_car.steerX = SteerXStandIn(pad);
    g_car.steerY = pad->Axis0();
}
