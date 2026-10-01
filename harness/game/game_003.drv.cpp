// Harness driver for src/game/game_003.cpp: call sites shaped like the originals.
#include "game/input.h"
#include "game/raceobj.h"
#include "game/racers.h"

// Stand-ins for globals owned by other TUs.
CInput       g_input;                   // 0x004AE20C
bool         g_752D33, g_752D80;
int          g_557A70;
volatile float g_timeNow;
float g_timeStep;              // 0x004AE1FC
CRaceObj     g_race;                    // 0x004A71A0
CThing       g_thing;                   // 0x004D4008
int          g_numLocalRacers;          // 0x0073A1C0
CRacerRecord g_racers[8];               // 0x0073A1D0
volatile int g_sink;

void SendRumble(CInput *in, char player) { g_sink = player; }

// 0x21930..0x219db: per player, mov cl,bl; mov edx,edi; call; test al,al
extern "C" __declspec(dllexport) void HarnessEntry(CInput *in)
{
    for (char p = 0; p < kNumPlayers; p++) {
        if (in->m_b3b[p] && in->UpdateRumble(p))
            SendRumble(in, p);
    }
}
