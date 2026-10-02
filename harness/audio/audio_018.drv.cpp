// Harness driver for src/audio/audio_018.cpp.
#include "soundcore.standins.h"
#include "audio/layeredloop.h"

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CLayeredLoop *loops, bool up)
{
    for (int i = 0; i < 6; i++)         // 0x14CD95: mov ecx,esi; mov al,[esp+0xc]
        loops[i].Update(up);
    g_sink++;
}
