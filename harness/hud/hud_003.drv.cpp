// Harness driver for src/hud/hud_003.cpp (boost icon renderer).
#include "hud/hudwidget.h"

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

CHudSprite g_icon;

// 0x4FCA0 is only ever stored into CHudSprite::draw (hud_006, 0x51583) and called through it.
HudDrawFn g_draw = HudDrawBoostIcon;

extern "C" __declspec(dllexport) void HarnessEntry(void *ctx)
{
    g_draw(&g_icon, ctx);
}
