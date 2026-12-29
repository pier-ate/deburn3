// Harness driver for src/audio/takedownrows.cpp.
#include "sfxplayer.standins.h"

float g_vol, g_pitch;
int   g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    g_sfx.PlayTakedownRow(k);             // 0xE8F73: mov eax,0x411560; ecx=step
    g_sink++;
}
