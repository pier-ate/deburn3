// Harness driver for src/fx/C_vt_003B122C.cpp.
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
#include "common/pin.h"

static void (*volatile g_opaque)();
static volatile int g_sink, g_sink2;

CBreakerState g_breakerState;
char g_netStorage[0x31000];
#define g_netSession (*(CNetSession *)g_netStorage)
char g_player[0x20000];
char g_car[0x2000];
void *volatile harness_escape[] = { &g_breakerState, g_netStorage, g_player, g_car };

// 0x17DF50: state=EAX, car=ECX, caller-pop.
int BreakerId(CBreakerState *state, int car)
{
    g_sink = (int)state;
    g_sink2 = car;
    g_opaque();
    return g_sink;
}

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
}
