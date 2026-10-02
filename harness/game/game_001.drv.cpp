// Harness driver for src/game/game_001.cpp (menu queries). Call sites load the input object
// (0x4AE20C) into EDX or ESI and the player into AL, then test AL.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile float g_timeNow;               // 0x004AE200
char g_player;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CInput &in = g_race.input;
    if (!in.ActivePadsConnected())      // 0x6399b
        g_sink = 1;
    if (in.MenuAccept(0))               // 0x7156c: xor al,al; mov esi,0x4ae20c
        g_sink = 2;
    if (in.MenuAccept(g_player))
        g_sink = 2;
    if (in.MenuSelect(0))               // 0xa41f3
        g_sink = 3;
    if (in.MenuBack(g_player))          // 0x71b3a: mov al,bl; mov edx,0x4ae20c
        g_sink = 4;
    if (in.MenuUp(0))
        g_sink = 5;
    if (in.MenuDown(0))
        g_sink = 6;
    if (in.MenuLeft(g_player))
        g_sink = 7;
}
