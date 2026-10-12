// Harness driver for src/hud/awards.cpp (award counter widget, empty widget).
#include "hud/awardswidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo, g_hudTextColour;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;
int            g_46469C;
bool           g_hudWideBar;
int            g_awardNames[5] = { 0x883, 0x884, 0x885 };

// The static widget objects (owned by the HUD manager TU).
CAwardsWidget g_awardsWidget0;          // 0x003FDE70
CAwardsWidget g_awardsWidget1;          // 0x003FEEE8
CBlankWidget  g_blankWidget;            // 0x003FE460

CHudWidget *g_widgets[2] = { &g_awardsWidget0, &g_awardsWidget1 };
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 0: g_awardsWidget0.Init(0, 1, 1, false); break;   // 0x52EB5: eax=1; push 0; ecx=eax; edx=0
    case 1: g_awardsWidget1.Init(1, 1, 1, false); break;   // 0x532B4: edx=eax=1
    case 2: g_blankWidget.Init(5, 1, 0); break;            // 0x52D7B: push 0; eax=1; ecx=5
    case 3: g_blankWidget.Init(5, 1, 0); break;
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
int *volatile g_escape46469C = &g_46469C;
bool *volatile g_escapeWideBar = &g_hudWideBar;
