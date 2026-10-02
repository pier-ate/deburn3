// Harness driver for src/audio/audio_011.cpp.
#include "soundcore.standins.h"
#include "sfxplayer.standins.h"

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_sfx.PlayIntro();                  // 0xE48CA: push 0x411560
    g_sfx.PlaySwoosh();                 // 0xE8EB5: mov esi,0x411560
    g_sfx.PlayCash();                   // 0xE8F5C: mov eax,0x411560
    g_sink++;
}
