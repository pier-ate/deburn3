// Harness driver for src/assets/vehiclelist.cpp: call sites shaped like the originals.
#include "assets/idlist.h"
#include "game/raceobj.h"               // g_race.trackList

CB3Game g_game;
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
    g_game.trackList.GetTrackPath(g_path, g_game.trackList.ids[n]);
}

// ---- the driver of assets_006.cpp before the merge (tools/filemerge.py) ----
struct CVehicleTables { char *t[5]; char data[0x4F8 - 0x14]; void Init(); };
char g_obj[0x1000];

extern "C" __declspec(dllexport) void HarnessEntry_assets_006(char **owner, CgsID id, int n)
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

// ---- the driver of assets_007.cpp before the merge (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_assets_007(CgsID id, int n)
{
    // 0x79797: push hi; push lo; mov esi,0x4d3000; call; test al,al
    if (g_game.trackList.IsEnabled(id))
        g_sink = 1;
    // 0x2d5f2: push hi; push lo; mov ecx,0x4d3000; call
    int i = g_game.trackList.Find(g_game.trackList.ids[n]);
    g_sink = i;
    // 0x797b1: push esi; push ebx; call
    if (g_game.trackList.GetRegion(id) == n)
        g_sink = 2;
}

// ---- the driver of assets_010.cpp before the merge (tools/filemerge.py) ----
struct SProfileRecord;
char IsInRegion(int entry, int region);
bool IsOnCourse(int region, int entry, int course);
int  GetCourse(int region, int entry);
int  GetCourseStatus(int region, int course, SProfileRecord *profile);
struct CMenu { char pad[0x254]; int region; char pad2[0x57c - 0x258]; int courses[0x100]; };

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry_assets_010(int entry, int region, CMenu *m, SProfileRecord *profile)
{
    // 0x1e3f3: push ebp; mov eax,esi; call; add esp,4; test al,al
    for (int i = 0; i < entry; i++)
        if (IsInRegion(i, region))
            g_sink++;
    // 0xd7154: push ebx; mov ecx,esi; mov eax,edi; call
    if (IsOnCourse(m->region, entry, region))
        g_sink = 2;
    // 0xd88da: mov eax,[ebx+0x254]; mov ecx,esi; call
    g_sink = GetCourse(m->region, entry);
    // 0xd84ab: push ecx; push eax; call (ebx = profile)
    g_sink = GetCourseStatus(m->region, m->courses[entry], profile);
    g_sink = (int)profile;
}
#pragma inline_depth()
