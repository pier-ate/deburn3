// Phase 1 multi-file harness test: callers in a different file
#include "raceobj.h"

extern "C" __declspec(dllexport) int HarnessEntry()
{
    int r = g_race.Check2d0();
    g_race.Set2f0(&g_thing);
    if (g_race.Is370())
        r++;
    if (g_race.Is390())
        r++;
    return r;
}
