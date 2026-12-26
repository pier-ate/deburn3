// Harness driver for src/game/game_003.cpp: call sites shaped like the originals.
#include "core/inobject.h"
#include "game/input.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "frontend/fefade.h"

// Stand-ins for globals owned by other TUs.
#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
CB3Game     g_game;                    // 0x004A71A0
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
