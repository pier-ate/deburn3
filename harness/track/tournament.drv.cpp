// Harness driver for src/track/tournament.cpp. The task's slots are virtual; an instance
// keeps the vtable, and the calls below go through it like the game's.
#include "game/raceobj.h"
#include "track/crashtournament.h"

#include "track/racetasks.h"

CB3TurnBasedCrashChallenge g_tournament;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3TurnBasedCrashChallenge *t)
{
    t->Construct();
    if (t->Prepare())
        g_sink = 1;
    t->OnEndOfChallenge();
    t->OnChallengeRestart();
    t->OnChallengeFinishDriving();
}
// ---- the driver of track_003.cpp until q2x (tools/filemerge.py) ----
extern CB3Game g_game;

struct CB3HUDLapTimer { char pad[0xd2]; bool last; char pad2[0xdb - 0xd3]; unsigned char lap, laps; };

extern "C" __declspec(dllexport) void HarnessEntry_track_003(CB3HUDLapTimer *w)
{
    // 0x60e14: mov ecx,0x4d5270; call; test al,al; je
    if (g_game.crashTournament.IsLastTurn())
        w->last = g_game.crashTournament.current[0] + 1 < g_game.crashTournament.count[0];
    w->lap = g_game.crashTournament.current[0] + 1;
    w->laps = g_game.crashTournament.count[0];
}
