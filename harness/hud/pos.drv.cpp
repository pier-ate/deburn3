// Harness driver for src/hud/pos.cpp (the race position widget); from the driver of the old hud_010.cpp.
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;
float          g_hudGridBottom, g_hudGridTop;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;
CB3HUDManager           g_hudManager;                   // 0x0054F900

// 0x1418A0 CSfxPlayer::PlayTimerTick: this=ESI, the volume on the stack (ret 4).
static void (*volatile g_sfxClobber)();
static volatile float g_musicPlayerVolume;
void CSfxPlayer::PlayTimerTick(float volume)
{
    CONV_STACK(volume);
    g_sfxClobber();
    g_musicPlayerVolume = volume;
    m_cooldown = 1;
    m_busy = 1;
}

// esc506: g_textBank's address escapes in the game (Init 0x53ED0 loads it after the m_totalText stores)
void *volatile g_escTextBank = &g_textBank;

CB3HUDPos g_positionWidget0;      // 0x003FD4A0
CB3HUDPos g_positionWidget1;      // 0x003FE5F0
CB3HUDComponent *g_widgets[2] = { &g_positionWidget0, &g_positionWidget1 };
float g_dt;
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 0: g_positionWidget0.Init(0, 1, 1, false, false, false); break;    // 0x52DC2
    case 1: g_positionWidget0.Init(0, 1, 1, true, false, false); break;     // 0x52E3A
    case 2: g_positionWidget1.Init(1, 1, 1, false, false, true); break;     // 0x531C7
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
