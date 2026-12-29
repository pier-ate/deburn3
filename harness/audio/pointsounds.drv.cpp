// Harness driver for src/audio/pointsounds.cpp.
#include "sfxplayer.standins.h"

float g_vol, g_pitch;
int   g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    g_sfx.StopStaticNoise();                  // 0xC13BD: mov edi,0x411560
    g_sfx.PlayPointsCount();
    g_sfx.PlayPointsTotal();
    g_sink++;
}
