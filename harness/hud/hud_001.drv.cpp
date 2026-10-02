// Harness driver for src/hud/hud_001.cpp (Crash Breaker widget).
#include "hud/crashbreakerwidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo, g_hudColourMid;
CVec2          g_hudAnchors[9], g_hudSlideDirs[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

CRacerSlot     g_racerSlots[8];         // 0x0064B380
CBreakerState *g_breakerStatePtr;
struct CBreakerState { int pad[4]; };
CBreakerState  g_breakerState;          // 0x00739C60

CCrashBreakerWidget g_crashBreaker;     // 0x003FDF10 (owned by the HUD manager TU)
CHudWidget *g_widget = &g_crashBreaker;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i)
        g_crashBreaker.Init(0, 3, 2);   // 0x533B8: push this; edx=0; ecx=3; eax=2
    g_widget->Update(g_dt);             // vtable slot 0
}
