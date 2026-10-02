// Harness driver for src/audio/audio_006.cpp.
#include "soundcore.standins.h"
#include "audio/sfxplayer.h"

CSfxPlayer g_sfx;
void *volatile harness_escape_sfx = &g_sfx;

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_sfx.StartSpeakerTest();           // 0x82B3F: push 0x411560
    g_sink++;
}
