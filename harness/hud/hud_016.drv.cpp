// Harness driver for src/hud/hud_016.cpp (start-timer widget, title text).
#include "hud/timerwidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo, g_hudColourMid;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

CTimerWidget g_timerWidget;             // 0x003FDFA8 (owned by the HUD manager TU)

CHudWidget *g_widget = &g_timerWidget;
float g_dt;
wchar_t g_titleBuf[64];
const wchar_t *g_titleSrc;
int g_titleSize;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 1)
        g_timerWidget.Init(0, 7, 1, false);     // 0x52D2C: push 0; eax=1; ecx=7; edx=0; esi=this
    else if (i == 2)
        FormatTitleText(g_titleBuf, g_titleSrc, g_titleSize, i == 3);
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
