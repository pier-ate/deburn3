// Harness driver for src/profile/profile_003.cpp: callers load the input object into EDI.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile float g_timeNow;
float g_timeStep;
volatile int g_sink;

// 0x165f0 calls Poll with edi = this+0x706c
void PollInput(CRaceObj *r)
{
    r->input.Poll();
    g_sink = 1;
}

extern "C" __declspec(dllexport) void HarnessEntry(CRaceObj *r, char p)
{
    g_race.input.ReleasePlayers();      // 0x67afe: mov edi,0x4ae20c
    g_race.input.ReleasePlayer(1);      // 0x664ee: mov bl,1; mov edi,0x4ae20c
    g_race.input.ReleasePlayer(p);
    PollInput(r);
}
