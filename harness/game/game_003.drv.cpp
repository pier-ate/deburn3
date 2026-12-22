// Harness driver for src/game/game_003.cpp: call sites shaped like the originals.
#include "game/input.h"
#include "game/raceobj.h"
#include "game/racers.h"

// Stand-ins for globals owned by other TUs.
bool         g_noFrontEndReturn, g_752D80;
void *g_feCurrentScreen;
volatile float g_timeNow;
float g_timeStep;              // 0x004AE1FC
CB3Game     g_game;                    // 0x004A71A0
CB3FrontEnd    g_frontEnd;                // 0x004D4008
CRaceState   g_raceState;               // 0x0073A184 (numLocal 0x73A1C0, racerPool 0x73A1D0)
volatile int g_sink;
void *volatile harness_escape[] = {&g_game};

void SendRumble(CInput *in, char player) { g_sink = player; }

// 0x21930..0x219db: per player, mov cl,bl; mov edx,edi; call; test al,al
extern "C" __declspec(dllexport) void HarnessEntry(CInput *in)
{
    for (char p = 0; p < kNumPlayers; p++) {
        if (in->m_b3b[p] && in->UpdateRumble(p))
            SendRumble(in, p);
    }
}
