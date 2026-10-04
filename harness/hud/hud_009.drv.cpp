// Harness driver for src/hud/hud_009.cpp (HUD manager loops).
#include "hud/hud013widget.h"
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "render/graphicsmgr.h"
#include "common/align.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
// g_hudWhite: defined in src/hud/hud_009.cpp (tools/datadefs.py)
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
// g_hud: defined in src/hud/hud_009.cpp (tools/datadefs.py)
CGraphicsManager g_graphicsManager;     // 0x004D6170

CHudWidget3AB3C8 g_hudWidget3AB3C8;     // 0x003FDFF0
CDistanceWidget  g_distanceWidget;      // 0x003FE410
CTimerWidget     g_timerWidget;         // 0x003FDFA8
CMessageWidget   g_messageWidgets[2];   // 0x003FE4B8, 0x003FF190

extern void __stdcall HudInitModeWidgets(CHud *hud);
extern void HudInitMessageWidgets(CHud *hud);
extern void __stdcall HudSetAllStates(CHud *hud);

CHudWidget *g_widgets[4] = { &g_hudWidget3AB3C8, &g_distanceWidget, &g_timerWidget, &g_messageWidgets[0] };
float g_dt;
int g_screenWidth, g_screenHeight, g_safeAreaLeft, g_safeAreaRight, g_safeAreaTop;
CVec2 g_a, g_b;

// Data-only address: CallReset gets no aligned entry, so 0x538B0 keeps its own `and esp,-8` (R7c).
static void CallReset() { g_hud.players[g_numPlayers].ResetView(); }
static void (*volatile g_cbReset)() = &CallReset;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 0: HudInitModeWidgets(&g_hud); break;      // 0x28A68
    case 1: g_hud.Update(g_dt); break;              // 0x1A1BA
    case 2: HudSetAllStates(&g_hud); break;         // 0x193774
    case 3: g_hud.Render(); break;                  // 0x1A774
    case 4: g_hud.Shutdown(); break;                   // 0x1AABAD
    case 5: HudInitMessageWidgets(&g_hud); break;   // 0x52C79
    case 6: g_cbReset(); break;   // 0x52AFA
    case 7: g_hud.players[g_numPlayers].SetRoot(&g_a, &g_b); break;   // 0x52B90
    }
    g_widgets[i & 3]->Update(g_dt);
}
