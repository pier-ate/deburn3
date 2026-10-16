// Harness driver for src/assets/vehiclelist.cpp: call sites shaped like the originals.
#include "assets/idlist.h"
#include "game/raceobj.h"               // g_race.trackList

CIdList g_vehicleList;                  // 0x004D2000
CRaceObj g_race;
volatile int g_sink;
volatile CgsID g_id;
char g_path[0x100];

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, int n, int cls)
{
    // 0x1490f5: push hi; push lo; mov ecx,0x4d2000; call; result indexes ids[]
    int i = g_vehicleList.IndexOf(id);
    g_id = g_vehicleList.ids[i];
    // 0x601cb: push edi; push esi; call; add esp,8
    if (GetVehicleClass(id) == cls)
        g_sink = 1;
    // 0xbcaa7: push ebp; push edi; push 0x4d2000; call
    g_id = g_vehicleList.GetNthOfClass(cls, n);
    // 0xbca97: push edi; mov ebx,0x4d2000; call
    g_sink = g_vehicleList.CountOfClass(cls);
    // 0x5f423: push hi; push lo; mov eax,0x4d4684; call
    g_race.trackList.GetTrackPath(g_path, g_race.trackList.ids[n]);
}
