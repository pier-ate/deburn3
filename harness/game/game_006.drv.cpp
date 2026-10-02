// Harness driver for src/game/game_006.cpp: call sites shaped like the originals.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile float g_timeNow;               // 0x004AE200
float g_timeStep;                       // 0x004AE1FC
volatile int g_sink;
static volatile float g_sinkF2;

// 0x21790: mov edx,esi; call 0x18110 (esi = the input object, from a caller's pointer)
bool ResetInputMenus(CInput *in)
{
    g_sink = 1;
    return in->ResetMenus();
}

// 0x21A50 ends with `mov eax,edi; ...; jmp 0x18170`
void UpdateInput(CInput *in, int x)
{
    g_sink = x;
    in->Update();
}

extern "C" __declspec(dllexport) void HarnessEntry(CInput *in, int x)
{
    if (ResetInputMenus(in))
        g_sink = 2;
    UpdateInput(in, x);
    // 0x677fb: or al,0xff; mov edx,0x4ae20c; call; comiss
    if (g_race.input.IdleTime(-1) > g_sinkF2)
        g_sink = 3;
    g_race.input.MarkActive(-1);        // 0x6782a
    g_race.input.StopRumble();          // 0x1679a: lea edi,[ebp+0x706c]; mov eax,edi
    if (g_race.input.StartPressed())    // 0x153ed4: mov edx,0x4ae20c
        g_sink = 4;
}
