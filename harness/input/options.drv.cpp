// Harness driver for src/input/options.cpp (game options).
extern const float g_k3A7ED8 = 0.01f;       // 0x003A7ED8 (rdataconst.h)
#include "input/options.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"

CB3Game g_game;                        // 0x004A71A0 (the options are at +0x7000)
bool  g_pal50Hz;
extern char g_progressiveScan;
int   g_language;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
float g_djVolumeScale = 1.0f, g_identVolumeScale = 0.85f;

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
    &g_viewModePlayer1, &g_viewModePlayer2, &g_musicPlayerVolume, &g_musicStreamVolume, &g_djLineVolume, &g_identVolume,
    &g_djOff, &g_musicStreamFlags, &g_musicSongFlags, &g_graphicsManager.m_screenOffset.x, &g_graphicsManager.m_screenOffset.y,
};
