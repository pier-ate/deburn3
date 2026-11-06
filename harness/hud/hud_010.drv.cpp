// Harness driver for src/hud/hud_010.cpp (view anchors, SetState, Register, position widget).
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec2          g_hudAnchors[9];
const int      g_hudStateMasks[7] = { 0, 1, 2, 4, 8, 15, 0 };
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime, g_frameTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;
CSfxPlayer     g_sfx;
CB3HUDManager           g_hudManager;                   // 0x0054F900

// 0x1418A0 CSfxPlayer::PlayTimerTick: this=ESI, the volume on the stack (ret 4).
static void (*volatile g_sfxClobber)();
static volatile float g_sfxVolume;
void CSfxPlayer::PlayTimerTick(float volume)
{
    CONV_STACK(volume);
    g_sfxClobber();
    g_sfxVolume = volume;
    m_cooldown = 1;
    m_busy = 1;
}

// esc506: g_textBank's address escapes in the game (Init 0x53ED0 loads it after the m_totalText stores)
void *volatile g_escTextBank = &g_textBank;

CB3HUDPos g_positionWidget0;      // 0x003FD4A0
CB3HUDPos g_positionWidget1;      // 0x003FE5F0
CB3HUDComponent *g_widgets[2] = { &g_positionWidget0, &g_positionWidget1 };
float g_dt;
CVec2 g_pivot, g_out;
#ifndef KH0
// esc422 (R7d): the CVec2 result of PivotPos aligned HarnessEntry's frame, which re-homed Init's this=EBX
// on the stack; the Init calls live in a plain helper with no aligned object.
static __declspec(noinline) void InitWidgets(int i)
{
    switch (i) {
    case 0: g_positionWidget0.Init(0, 1, 1, false, false, false); break;    // 0x52DC2
    case 1: g_positionWidget0.Init(0, 1, 1, true, false, false); break;     // 0x52E3A
    case 2: g_positionWidget1.Init(1, 1, 1, false, false, true); break;     // 0x531C7
    }
}
static __declspec(noinline) void PivotHelper(int i)
{
    g_out = g_hudManager.players[i & 1].PivotPos(g_pivot);          // 0x54922
}
#endif
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
#ifndef KH0
    InitWidgets(i);
#endif
    switch (i) {
#ifdef KH0
    case 0: g_positionWidget0.Init(0, 1, 1, false, false, false); break;    // 0x52DC2
    case 1: g_positionWidget0.Init(0, 1, 1, true, false, false); break;     // 0x52E3A
    case 2: g_positionWidget1.Init(1, 1, 1, false, false, true); break;     // 0x531C7
#endif
    case 3: g_hudManager.players[i & 1].SetState(3); break;                        // 0x279B4
    case 4: g_hudManager.players[0].SetState(1); break;                            // 0x5363A
#ifdef KH0
    case 5: g_out = g_hudManager.players[i & 1].PivotPos(g_pivot); break;          // 0x54922
#else
    case 5: PivotHelper(i); break;
#endif
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
