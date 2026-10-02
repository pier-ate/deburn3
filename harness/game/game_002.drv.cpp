// Harness driver for src/game/game_002.cpp (menu queries + GetPads). Call sites load the input
// object (0x4AE20C) into EDX or ESI and the player into AL, then test AL.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile float g_timeNow;               // 0x004AE200
char g_player;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int edge)
{
    CInput &in = g_race.input;
    if (in.MenuRight(0))                // 0x71e24: xor al,al; mov edx,0x4ae20c
        g_sink = 1;
    if (in.MenuPressed19(g_player))     // 0x71e5d: mov al,[edi+0x18]; mov edx,0x4ae20c
        g_sink = 2;
    if (in.MenuPressed10(0))
        g_sink = 3;
    if (in.ButtonAPressed(-1, true))    // 0x8db53: or al,0xff; mov ebx,1; mov esi,0x4ae20c
        g_sink = 4;
    if (in.ButtonAPressed(g_player, edge != 0))
        g_sink = 4;
    if (in.MenuPressed12(0))
        g_sink = 5;
    if (in.MenuPressed13(0))
        g_sink = 6;
    if (in.MenuPressed16(g_player))
        g_sink = 7;
    if (in.MenuPressed17(g_player))
        g_sink = 8;
    if (in.AnyComboHeld())              // 0x7babf
        g_sink = 9;
}
