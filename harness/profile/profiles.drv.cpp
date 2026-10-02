// Harness driver for src/profile/profiles.cpp: call sites shaped like the originals.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile int g_sink;

// 0x18250 StopRumble: mov edi,eax; ...; call 0x21b40; pop edi; ret
void StopRumbleLike(CInput *in)
{
    in->stop[0] = true;
    in->OutputRumble();
}

extern "C" __declspec(dllexport) void HarnessEntry(CInput *in, int x)
{
    StopRumbleLike(in);
    g_sink = x;
    g_race.input.OutputRumble();
}
