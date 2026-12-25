// Harness driver for src/input/input_001.cpp (game options).
extern const float g_k3A7ED8 = 0.01f;       // 0x003A7ED8 (rdataconst.h)
#include "input/options.h"
#include "game/raceobj.h"

CB3Game g_game;                        // 0x004A71A0 (the options are at +0x7000)
bool  g_pal50Hz;
extern char g_45B9B8;
int   g_language;
int   g_viewModeA, g_viewModeB;
float g_screenOffsetX, g_screenOffsetY;
float g_sfxVolume, g_sfxVolume2, g_sfxLevelA, g_sfxLevelB;
float g_sfxScaleA = 1.0f, g_sfxScaleB = 0.85f;
bool  g_soundMono, g_sfxAltMixer;
unsigned char g_sfxMixFlagsB;
unsigned int  g_sfxMixFlagsA;

static CGameOptions *Options() { return (CGameOptions *)((char *)&g_game + 0x7000); }

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 0)
        Options()->Reset();             // 0x15B28: lea esi,[ebp+0x7000]
    else if (i == 1)
        Options()->Apply();             // 0x69567: mov eax,0x4AE1A0
    else
        Options()->ApplySound();        // 0x69554: mov edi,0x4AE1A0
}

// Address-taken in the game (members of g_game and of the 0x411560 sound block; rule 7).
void *volatile g_optEscapes[] = {
    &g_viewModeA, &g_viewModeB, &g_sfxVolume, &g_sfxVolume2, &g_sfxLevelA, &g_sfxLevelB,
    &g_soundMono, &g_sfxMixFlagsA, &g_sfxMixFlagsB, &g_screenOffsetX, &g_screenOffsetY,
};
