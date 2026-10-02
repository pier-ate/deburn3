// Harness driver for src/audio/audio_005.cpp. The shared audio-core stand-ins let the parameter
// block escape through Play/SetParams, as the real callees do (wave3-audio.md rule 1).
#include "audio/ambientaudio.h"
#include "soundcore.standins.h"

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    PlayMenuLoop();                     // 0x168483
    g_sink++;
}
