// Harness driver for src/fx/C_vt_003B122C.cpp.
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
#include "common/pin.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"

static void (*volatile g_opaque)();
static volatile int g_sink, g_sink2;

CBreakerState g_breakerState;
char g_netStorage[0x31000];
#define g_netSession (*(CNetSession *)g_netStorage)
char g_player[0x20000];
char g_car[0x2000];
void *volatile harness_escape[] = { &g_race, &g_raceState, &g_735524, g_laneKeys, g_laneValues, g_breakerIdBase, &g_breakerRandScale, &g_breakerState, g_netStorage, g_player, g_car };

// 0x17DF50 BreakerId stand-in: state=EAX, car=ECX, caller-pop.
int BreakerId(CBreakerState *state, int car)
{
    g_sink = (int)state;
    g_sink2 = car;
    g_opaque();
    return g_sink;
}

// 0x17310 CRaceObj::IsShowingReplay stand-in: this=EAX, ret AL.
bool CRaceObj::IsShowingReplay()
{
    g_sink = (int)this;
    g_opaque();
    return g_sink != 0;
}

CRaceObj g_race;
CRaceState g_raceState;
CLapSource *g_735524;
SLaneKey g_laneKeys[128];
int g_laneValues[128];
int g_breakerIdBase[0x100];
float g_breakerRandScale;

int g_scaleMode, g_scaleA, g_scaleB;

extern "C" __declspec(dllexport) void HarnessEntry(int i, unsigned char a, unsigned char b)
{
    NetPlayersFlag4D9A(&g_netSession);
    g_opaque();
    NetPlayersFlag4D9B(&g_netSession);
    // 0x112187: ebx = player, edi = car, esi = state
    BreakerHit(g_player, g_car + i, &g_breakerState);
    g_sink = g_breakerState.AwardTotal(i);
    g_sink += BreakerKind(a, b, &g_breakerState);
    g_sink += BreakerScale(g_scaleA, g_scaleMode, g_scaleB);
    g_breakerState.AddAward(i, g_sink);
    BreakerRefresh(&g_breakerState);
    g_sink += BreakerIdBody(&g_breakerState, (int)g_car);
    BreakerAddCar(&g_breakerState, g_car + i);
    BreakerAddTracked(&g_breakerState, g_car + i, g_player, a != 0);
    g_sink += BreakerSlotShare(&g_breakerState, i);
    g_sink += BreakerPlayedCount(&g_breakerState, i);
    g_sink += CrashBreakersLeft(&g_breakerState, i);
}
