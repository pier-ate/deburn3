// Harness driver for src/hud/hud_007.cpp (lap counter widget).
#include "hud/lapwidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A55F8 = 0.75f;
extern const float g_k389CB8 = 47.0f;
extern const float g_k389CB4 = 56.0f;
extern const float g_k387C04 = 0.06f;
extern const float g_k3A2D50 = 2.5f;   // 0x003A55F8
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

// The static widget objects (owned by the HUD manager TU).
CLapWidget g_lapWidget0;                // 0x003FD4F8
CLapWidget g_lapWidget1;                // 0x003FE648

CHudWidget *g_widgets[2] = { &g_lapWidget0, &g_lapWidget1 };
// The game reloads g_textBank after the m_totalText stores (R6g).
void *volatile harness_escape[] = { &g_textBank };
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // The four Init call sites in the HUD manager (0x52E52, 0x53010, 0x53161, 0x531EC):
    // push compact; push this; mov eax,1; mov ecx,7; edx=player; call; result unused.
    switch (i) {
    case 0: g_lapWidget0.Init(0, 7, 1, false); break;
    case 1: g_lapWidget0.Init(0, 7, 1, false); break;
    case 2: g_lapWidget0.Init(0, 7, 1, true); break;
    case 3: g_lapWidget1.Init(1, 7, 1, true); break;
    }
    // Update is only reached through the vtable.
    g_widgets[i & 1]->Update(g_dt);
}
