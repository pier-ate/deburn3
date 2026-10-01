// Harness driver for src/hud/hud_004.cpp (distance widget).
#include "hud/distancewidget.h"

// Stand-ins for globals owned by other TUs.
CGameMode     *g_currentMode;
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
CRaceSub       g_raceSub;
CRaceObjHud    g_raceObj;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_hudBoundTexture, *g_d3dTexture, *g_boostTexture;
unsigned       g_hudBatchCount;

CDistanceWidget g_distanceWidget;       // 0x003FE410 (owned by the HUD manager TU)

CHudWidget *g_widget = &g_distanceWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i) {
        // 0x52D02: the manager sets the init fields, then calls Init with this in ESI
        g_distanceWidget.m_active = false;
        g_distanceWidget.m_initAnchor = 7;
        g_distanceWidget.m_initFlags = 1;
        g_distanceWidget.Init();
    }
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
