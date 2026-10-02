// Harness driver for src/audio/audio_008.cpp.
#include "sfxplayer.standins.h"

float g_vol, g_pitch;
int   g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    g_sfx.Func_141F90(1.0f, 1.0f);      // 0xB5DF3: mov esi,0x411560
    g_sfx.Func_141F90(g_vol, g_pitch);
    g_sfx.Func_141FF0();
    g_sink++;
}
