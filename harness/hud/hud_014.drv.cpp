// Harness driver for src/hud/hud_014.cpp (speedometer).
#include "hud/speedwidget.h"
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
extern const float g_k3A55F8 = 0.75f;   // 0x003A55F8 (rdataconst.h)

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextBank     *g_textBank;
CFont         *g_hudFont;
void *volatile harness_escape_hudFont = &g_hudFont;     // written elsewhere in the game (wave1 rule 6)
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

CSpeedWidget g_speedWidget0;            // 0x003FDD48 (owned by the HUD manager TU)
CSpeedWidget g_speedWidget1;            // 0x003FEE98

CHudWidget *g_widgets[2] = { &g_speedWidget0, &g_speedWidget1 };
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 12 call sites in the HUD manager, e.g. 0x52DA9: push 0; mov eax,1; mov ecx,5;
    // mov ebx,0x3FDD48; call. The result is unused.
    switch (i) {
    case 0: g_speedWidget0.Init(0, 5, 1); break;
    case 1: g_speedWidget0.Init(0, 5, 1); break;
    case 2: g_speedWidget1.Init(1, 5, 1); break;
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
