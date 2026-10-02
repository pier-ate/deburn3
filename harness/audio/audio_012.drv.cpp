// Harness driver for src/audio/audio_012.cpp.
#include "sfxplayer.standins.h"

float g_vol, g_pitch;
int   g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    g_sfx.Func_1423C0();
    g_sfx.Func_1423F0();
    g_sfx.Func_142420();
    g_sfx.Func_142450();
    g_sfx.Func_142480();
    g_sink++;
}
