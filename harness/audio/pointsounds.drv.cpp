// Harness driver for src/audio/pointsounds.cpp.
#include "sfxplayer.standins.h"

float g_vol, g_pitch;
int   g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    g_sfx.StopVoice();                  // 0xC13BD: mov edi,0x411560
    g_sfx.Func_1421A0();
    g_sfx.Func_1421D0();
    g_sink++;
}
