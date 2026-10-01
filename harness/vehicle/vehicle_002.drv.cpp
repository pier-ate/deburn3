// Harness driver for src/vehicle/vehicle_002.cpp.
#include "vehicle/carentity.h"

CCarEntity g_cars[4];
CVec4      g_vec[8];
float      g_f[4];

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int i, CCarEntity *car, CVec4 *pt)
{
    // 0x10A11E: push edi (point); lea eax,[esp+..] (impulse); call 0x1064B0 with car in ESI.
    CVec4 imp = g_vec[i];
    if (g_f[0] > g_f[1])
        car->ApplyImpulse(imp, *pt);
    CVec4 f = g_vec[i + 1];
    g_cars[i].ApplyForce(f, *pt);
    car->ApplyForce(g_vec[2], g_vec[i + 3]);
    CVec4 t;
    car->TorqueAt(t, *pt, g_vec[5]);
    g_vec[6] = t;
    car->ApplyImpulse(g_vec[4], g_vec[i + 2]);
}
#pragma inline_depth()
