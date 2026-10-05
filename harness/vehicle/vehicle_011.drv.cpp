// Harness driver for src/vehicle/vehicle_011.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"
#include "common/pin.h"
#include <stdlib.h>
#include "game/raceobj.h"
#include "vehicle/raceresults.h"
#include "vehicle/netsnapshot.h"

CRaceObj   g_race;
CRaceState g_raceState;
CSnapSession *g_session;
void *volatile harness_escape[] = { &g_race, &g_raceState, &g_session };

// 0x194200: b=ECX, a=EDX, leaf.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a)
{
    if (a->state == 3 && b->state == 3)
        return a->rank < b->rank;
    return a->lap > b->lap;
}

// The CRT qsort (0x2434C0) is outside LTCG.
static void (*volatile g_fp)();
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_fp();
    cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);
PIN_FUNC(RaceProgressAhead);

struct CWorldStub { char pad[0x126B50]; CRaceResults results; };
CWorldStub g_world;
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CRacer **list, int n)
{
    if (g_world.results.Init())         // 0x1AA279: lea esi,[ebp+0x126B50]
        g_sink++;
    qsort(list, n, 4, CompareRacers);
    UpdateRaceResults(&g_world.results);    // 0x1AA834: lea ecx,[ebp+0x126B50]; push ecx
}
