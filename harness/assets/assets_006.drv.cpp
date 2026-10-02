// Harness driver for src/assets/assets_006.cpp: call sites shaped like the originals.
#include "assets/idlist.h"

struct CVehicleTables { char *t[5]; char data[0x4F8 - 0x14]; void Init(); };

CIdList g_vehicleList;                  // 0x004D2000
volatile int g_sink;
char g_obj[0x1000];

extern "C" __declspec(dllexport) void HarnessEntry(char **owner, CgsID id, int n)
{
    // 0x12eb59: mov eax,[edi+0x1c]; add eax,0x220; call
    ((CVehicleTables *)(owner[7] + 0x220))->Init();
    // 0x601de: push edi; push esi; mov eax,0x4d2000; call; test al,al
    if (g_vehicleList.Contains(id))
        g_sink = 1;
    // 0x1490fa: push hi; push lo; lea eax,[esp+8]; call
    char path[0x80];
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[n]);
    g_sink = path[n];
}
