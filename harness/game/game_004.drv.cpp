// Harness driver for src/game/game_004.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "frontend/fefade.h"

// Stand-ins for globals owned by other TUs.
CB3Game   g_game;                      // 0x004A71A0 (input at +0x706C = 0x004AE20C)
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };

int   g_joltType;                       // 0x004A1CA8 "Big Air jolt type"
float g_joltAmount = 1.0f;              // 0x003C8454
float g_joltTime = 0.05f;               // 0x003C8458
float g_joltFade;                       // 0x004A1CAC

struct CCar { char pad[0x27d0]; char player; };

extern "C" __declspec(dllexport) void HarnessEntry(CCar *car, char air)
{
    // 0x196b47: push fade; push 0; push (float)air*time; push player; push type;
    //           movss xmm0,amount; mov edx,0xffff; mov eax,0x4ae20c; call
    g_game.input.Jolt(g_joltType, car->player, g_joltAmount, (float)air * g_joltTime, 0.0f,
                 g_joltFade, 0xffff);
}
