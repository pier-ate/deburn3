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

CB3Game   g_game;
CRaceState g_raceState;
CSnapSession *g_session;
void *volatile harness_escape[] = { &g_game, &g_raceState, &g_session };

// 0x194200: b=ECX, a=EDX, leaf.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a)
{
    if (a->state == 3 && b->state == 3)
        return a->rank < b->rank;
    return a->lap > b->lap;
}

// The CRT qsort (0x2434C0) is outside LTCG.
static void (*volatile g_fp)();
static int g_fsA, g_fsB;
static void __fastcall FSink(const void *x, const void *y) { g_fsA = (int)x; g_fsB = (int)y; }
PIN_FUNC(FSink);
bool CRaceProgress::IsAheadOf(const CRaceProgress *b) const
{
    FSink(b, this);
    if (state == 3 && b->state == 3)
        return rank < b->rank;
    return lap > b->lap;
}
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_fp();
    cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

struct CWorldStub { char pad[0x126B50]; CRaceResults results; };
CWorldStub g_worldStub;
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CRacer **list, int n)
{
    if (g_worldStub.results.Init())         // 0x1AA279: lea esi,[ebp+0x126B50]
        g_sink++;
    qsort(list, n, 4, CompareRacers);
    UpdateRaceResults(&g_worldStub.results);    // 0x1AA834: lea ecx,[ebp+0x126B50]; push ecx
}
