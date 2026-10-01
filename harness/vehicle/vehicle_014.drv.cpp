// Harness driver for src/vehicle/vehicle_014.cpp.
#include "vehicle/netsnapshot.h"

CSnapshotBuffer g_snapshot;
CSnapRaceState  g_snapRaceState;
CSnapSession   *g_session;
int g_gameMode, g_gameSubMode;
int g_sink;

void SendSnapshot() { g_sink++; }       // 0x2AF10 stand-in

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x2B9A0: mov eax,0x64B288; call 0x190110; call 0x2AF10 (result ignored)
    g_snapshot.FillHeader();
    SendSnapshot();
    if (n)
        g_snapshot.FillHeader();
}

// The race state, session pointer and mode globals are address-taken elsewhere in the game, so
// stores through `this` may alias them. Escape them here too.
void *volatile g_escape[] = { &g_snapRaceState, &g_session, &g_gameMode, &g_gameSubMode };
