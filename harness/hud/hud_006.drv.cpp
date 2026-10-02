// Harness driver for src/hud/hud_006.cpp (button prompt).
#include "hud/buttonwidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextDB       *g_textDB;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
void *volatile harness_escape_hudTextures = &g_hudTextures;   // written elsewhere in the game (wave1 rule 6)
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
volatile float g_timeNow;               // 0x004AE200
bool           g_hudShowIcon;
CTexture      *g_hudBoundTexture, *g_d3dTexture, *g_boostTexture;
unsigned       g_hudBatchCount;

CButtonWidget g_buttonWidget;           // 0x003FF304 (owned by the HUD manager TU)

CHudWidget *g_widget = &g_buttonWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // Two call sites in the HUD manager (0x5335B, 0x533A2): push 0; mov eax,2; mov ecx,7;
    // mov edi,0x3FF304; call. The result is unused.
    if (i)
        g_buttonWidget.Init(0, 7, 2);
    else
        g_buttonWidget.Init(0, 7, 2);
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
