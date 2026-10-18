// Harness driver for src/hud/hud_009.cpp (HUD manager loops).
#include "hud/hud013widget.h"
#include "core/rdataconst.h"
extern const float g_k3A2D50 = 2.5f;
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "render/graphicsmgr.h"
#include "hud/letterboxwidget.h"
#include "hud/buttonwidget.h"
#include "hud/crashbreakerwidget.h"
#include "hud/hud3ab32cwidget.h"
#include "hud/strikeout.h"
#include "hud/countdownwidget.h"
#include "hud/barwidget.h"
#include "hud/speedwidget.h"
#include "hud/positionwidget.h"
#include "hud/lapwidget.h"
#include "hud/timewidget.h"
#include "hud/awardswidget.h"
#include "render/boostwidget.h"
#include "common/align.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
// g_hudManager.white: defined in src/hud/hud_009.cpp (tools/datadefs.py)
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
// g_hudManager: defined in src/hud/hud_009.cpp (tools/datadefs.py)
CGraphicsManager g_graphicsManager;     // 0x004D6170

CB3HUDScoreList g_hudWidget3AB3C8;     // 0x003FDFF0
CB3HUDEscapeDistance  g_distanceWidget;      // 0x003FE410
CB3HUDTimer     g_timerWidget;         // 0x003FDFA8
CMessageWidget   g_messageWidget0, g_messageWidget1;    // 0x003FE4B8, 0x003FF190
CLetterboxWidget g_letterbox;           // 0x003FF2C8
CB3HUDCrashCombo g_popupBarWidget;      // 0x003FF338
CB3HUDLap    g_buttonWidget;        // 0x003FF304
CB3HUDCrashStyle g_crashBreaker0, g_crashBreaker1;   // 0x003FDF10, 0x003FEF88
CB3HUDCrashTimer g_countdownWidget;     // 0x003FDF70
CB3HUDPrimaryMessage    g_strikeWidget0, g_strikeWidget1;      // 0x003FE268, 0x003FEFE8
CB3HUDScore       g_barWidget0, g_barWidget1;        // 0x003FDC00, 0x003FED50
CB3HUDSpeedo     g_speedWidget0, g_speedWidget1;    // 0x003FDD48, 0x003FEE98
CB3HUDPos  g_positionWidget0, g_positionWidget1;  // 0x003FD4A0, 0x003FE5F0
CB3HUDBoostBar  g_boostWidget0, g_boostWidget1;    // 0x003FD550, 0x003FE6A0
CB3HUDLapTimer       g_lapWidget0, g_lapWidget1;        // 0x003FD4F8, 0x003FE648
CB3HUDTakedowns    g_awardsWidget0, g_awardsWidget1;  // 0x003FDE70, 0x003FEEE8
CBlankWidget     g_blankWidget;                     // 0x003FE460
CTimeWidget      g_timeWidget;                      // 0x003FDD98
struct SHud3FE250 { char m_00; char pad01[3]; int m_04; int m_08; };
SHud3FE250       g_hud3FE250;                       // 0x003FE250
float            g_hudViewWidth, g_hudViewHeight;   // 0x0054FA88, 0x0054F8F0
bool             g_hudWideBar;                      // 0x004D617F
bool *volatile   g_escapeWideBar = &g_hudWideBar;

extern void __stdcall HudInitModeWidgets(CB3HUDManager *hud);
extern void HudInitMessageWidgets(CB3HUDManager *hud);
extern void __stdcall HudSetAllStates(CB3HUDManager *hud);
extern void HudInitLayoutWidgetsA(CB3HUDManager *hud);
extern void HudInitLayoutWidgetsB(CB3HUDManager *hud);

CB3HUDComponent *g_widgets[4] = { &g_hudWidget3AB3C8, &g_distanceWidget, &g_timerWidget, &g_messageWidget0 };
float g_dt;
int g_screenWidth, g_screenHeight, g_safeAreaLeft, g_safeAreaRight, g_safeAreaTop;
CVec2 g_a, g_b;

// Data-only address: CallReset gets no aligned entry, so 0x538B0 keeps its own `and esp,-8` (R7c).
static void CallReset() { g_hudManager.players[g_numPlayers].ResetView(); }
static void (*volatile g_cbReset)() = &CallReset;

// 0x53300 / 0x53420 are called from 0x52AB0 (an 8-aligned frame): provider helpers.
static __declspec(noinline) void CallLayoutA() { ALIGN_PROVIDER(); HudInitLayoutWidgetsA(&g_hudManager); }
static __declspec(noinline) void CallLayoutB() { ALIGN_PROVIDER(); HudInitLayoutWidgetsB(&g_hudManager); }

// 0x52AB0 is called from 0x26050 (realign8, aligned at the call) and 0x1AA100: an aligned provider helper.
static __declspec(noinline) void CallSetup() { ALIGN_PROVIDER(); g_hudManager.Setup(); }

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 0: HudInitModeWidgets(&g_hudManager); break;      // 0x28A68
    case 1: g_hudManager.Update(g_dt); break;              // 0x1A1BA
    case 2: HudSetAllStates(&g_hudManager); break;         // 0x193774
    case 3: g_hudManager.Render(); break;                  // 0x1A774
    case 4: g_hudManager.Shutdown(); break;                   // 0x1AABAD
    case 5: HudInitMessageWidgets(&g_hudManager); break;   // 0x52C79
    case 6: g_cbReset(); break;   // 0x52AFA
    case 7: g_hudManager.players[g_numPlayers].SetRoot(&g_a, &g_b); break;   // 0x52B90
    case 8: CallLayoutA(); break;   // 0x52C6B
    case 9: CallLayoutB(); break;   // 0x52C72
    case 10: g_hudManager.SetViews(g_numPlayers); break;   // 0x20A8A
    case 11: g_hudManager.PrepareNormalComponents(); break;   // 0x52B33 (CB3HUDManager::Setup)
    case 12: CallSetup(); break;   // 0x2675B / 0x1AA558 (this=EBX)
    }
    g_widgets[i & 3]->Update(g_dt);
}
