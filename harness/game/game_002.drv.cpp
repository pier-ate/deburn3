// Harness driver for src/game/game_002.cpp (menu queries + GetPads). Call sites load the input
// object (0x4AE20C) into EDX or ESI and the player into AL, then test AL.
#include "game/raceobj.h"
#include "frontend/fefade.h"

CB3Game g_game;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
char g_player;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int edge)
{
    CInput &in = g_game.input;
    if (in.MenuRight(0))                // 0x71e24: xor al,al; mov edx,0x4ae20c
        g_sink = 1;
    if (in.MenuPressed19(g_player))     // 0x71e5d: mov al,[edi+0x18]; mov edx,0x4ae20c
        g_sink = 2;
    if (in.MenuPressed10(0))
        g_sink = 3;
    if (in.ButtonAPressed(true, -1))    // 0x8db53: or al,0xff; mov ebx,1; mov esi,0x4ae20c
        g_sink = 4;
    if (in.ButtonAPressed(edge != 0, g_player))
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

// ---- the driver of game_004.cpp until q2x (tools/filemerge.py) ----
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };

int   g_joltType;                       // 0x004A1CA8 "Big Air jolt type"
float g_joltAmount = 1.0f;              // 0x003C8454
float g_joltTime = 0.05f;               // 0x003C8458
float g_joltFade;                       // 0x004A1CAC

struct CCar { char pad[0x27d0]; char player; };

extern "C" __declspec(dllexport) void HarnessEntry_game_004(CCar *car, char air)
{
    // 0x196b47: push fade; push 0; push (float)air*time; push player; push type;
    //           movss xmm0,amount; mov edx,0xffff; mov eax,0x4ae20c; call
    g_game.input.Jolt(g_joltType, car->player, g_joltAmount, (float)air * g_joltTime, 0.0f,
                 g_joltFade, 0xffff);
}
