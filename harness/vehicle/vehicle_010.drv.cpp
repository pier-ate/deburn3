// Harness driver for src/vehicle/vehicle_010.cpp.
#include "vehicle/vehiclemodelset.h"

CVehicleModelSet g_vehicleModelSet;
struct CCarRecord { char pad[0x13B0]; int alt; int altName; };
int  g_stats[3];
void UseStats(int a, int b, int c) { g_stats[0] = a + b * c; }

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CCarRecord *rec)
{
    // 0x18D184: mov ecx,0x734FC0; call; mov [ebx+0x13B0],eax
    rec->alt = g_vehicleModelSet.GetAltValue();
    rec->altName = 0x735388;
    // 0xC4E01: three lea/push of locals; mov eax,0x734FC0; call
    int a, b, c;
    g_vehicleModelSet.GetStats(&a, &b, &c);
    UseStats(a, b, c);
}
#pragma inline_depth()
