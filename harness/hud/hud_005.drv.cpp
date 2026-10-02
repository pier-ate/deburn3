// Harness driver for src/hud/hud_005.cpp (message widget).
#include "hud/messagewidget.h"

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
float          g_timeStep;              // 0x004AE1FC
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

float *volatile g_timeStepAddr = &g_timeStep;   // the game takes its address somewhere

CMessageWidget g_messageWidget;         // 0x003FE4B8 (owned by the HUD manager TU)
CHudWidget *g_widget = &g_messageWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_widget->Update(g_dt);             // vtable slot 0
}
