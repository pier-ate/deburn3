// Harness driver for src/assets/assets_007.cpp: call sites shaped like the originals.
#include "assets/idlist.h"
#include "game/raceobj.h"               // g_race.trackList

CRaceObj g_race;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, int n)
{
    // 0x79797: push hi; push lo; mov esi,0x4d3000; call; test al,al
    if (g_race.trackList.IsEnabled(id))
        g_sink = 1;
    // 0x2d5f2: push hi; push lo; mov ecx,0x4d3000; call
    int i = g_race.trackList.Find(g_race.trackList.ids[n]);
    g_sink = i;
    // 0x797b1: push esi; push ebx; call
    if (g_race.trackList.GetRegion(id) == n)
        g_sink = 2;
}
