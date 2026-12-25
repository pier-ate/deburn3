// Harness driver for src/audio/audio_009.cpp. The shared audio-core stand-ins let the parameter
// block escape through Play/SetParams, as the real callees do (wave3-audio.md rule 1).
#include "audio/ambientaudio.h"
#include "soundcore.standins.h"

CRandom g_audioRandom;
extern const CgsID kStartSound;
void *volatile harness_escape2 = &g_audioRandom;

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CSfxVoiceOwner *o)
{
    o->PlayStart();                     // 0xC07CF
    g_sink++;
}
