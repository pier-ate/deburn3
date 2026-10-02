// Harness driver for src/audio/audio_007.cpp.
#include "soundcore.standins.h"
#include "audio/sfxplayer.h"
#include "vehicle/carentity.h"

CSfxPlayer g_sfx;
CCarEntity *g_playerCar;
void *volatile harness_escape_sfx[] = {&g_sfx, &g_playerCar};

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_sfx.StartEffectsTest();           // 0x82B00: push 0x411560
    g_sink++;
}
