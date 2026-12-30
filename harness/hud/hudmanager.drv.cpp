// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/hud/hudmanager.cpp (HUD manager loops).
#include "hud/scorelist.h"
#include "core/rdataconst.h"
#include "hud/distancewidget.h"
#include "hud/timerwidget.h"
#include "hud/messagewidget.h"
#include "render/graphicsmgr.h"
#include "hud/letterboxwidget.h"
#include "hud/buttonwidget.h"
#include "hud/crashbreakerwidget.h"
#include "hud/crashcombo.h"
#include "hud/awardmessage.h"
#include "hud/countdownwidget.h"
#include "hud/hudscore.h"
#include "hud/speedwidget.h"
#include "hud/playercars.h"             // g_numPlayers
#include "hud/positionwidget.h"
#include "hud/lapwidget.h"
#include "hud/timewidget.h"
#include "hud/takedownswidget.h"
#include "render/boostwidget.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;
float          g_hudGridBottom, g_hudGridTop;
// g_hudManager.white: defined in src/hud/hudmanager.cpp (tools/datadefs.py)
extern const int g_hudStateMasks[];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;
// g_hudManager: defined in src/hud/hudmanager.cpp (tools/datadefs.py)
CGraphicsManager g_graphicsManager;     // 0x004D6170

extern CB3HUDScoreList g_scoreListWidget;     // 0x003FDFF0
extern CB3HUDEscapeDistance g_distanceWidget;      // 0x003FE410
extern CB3HUDTimer g_timerWidget;         // 0x003FDFA8
extern CMessageWidget g_messageWidget1;  extern CMessageWidget g_messageWidget0;    // 0x003FE4B8, 0x003FF190
extern CLetterboxWidget g_letterbox;           // 0x003FF2C8
extern CB3HUDCrashCombo g_crashComboWidget;      // 0x003FF338
extern CB3HUDImpactTime g_impactTimeWidget;        // 0x003FF304
extern CB3HUDCrashStyle g_crashBreaker1;  extern CB3HUDCrashStyle g_crashBreaker0;   // 0x003FDF10, 0x003FEF88
extern CB3HUDCrashTimer g_countdownWidget;     // 0x003FDF70
extern CB3HUDPrimaryMessage g_primaryMessage1;  extern CB3HUDPrimaryMessage g_primaryMessage0;      // 0x003FE268, 0x003FEFE8
extern CB3HUDScore g_scoreWidget1;  extern CB3HUDScore g_scoreWidget0;        // 0x003FDC00, 0x003FED50
extern CB3HUDSpeedo g_speedWidget1;  extern CB3HUDSpeedo g_speedWidget0;    // 0x003FDD48, 0x003FEE98
extern CB3HUDPos g_positionWidget1;  extern CB3HUDPos g_positionWidget0;  // 0x003FD4A0, 0x003FE5F0
extern CB3HUDBoostBar g_boostWidget1;  extern CB3HUDBoostBar g_boostWidget0;    // 0x003FD550, 0x003FE6A0
extern CB3HUDLapTimer g_lapWidget1;  extern CB3HUDLapTimer g_lapWidget0;        // 0x003FD4F8, 0x003FE648
extern CB3HUDTakedowns g_takedownsWidget1;  extern CB3HUDTakedowns g_takedownsWidget0;  // 0x003FDE70, 0x003FEEE8
extern CBlankWidget g_blankWidget;                     // 0x003FE460
extern CTimeWidget g_timeWidget;                      // 0x003FDD98
struct SHud3FE250 { char m_00; char pad01[3]; int m_04; int m_08; };
extern SHud3FE250 g_hud3FE250;                       // 0x003FE250
float            g_hudViewWidth, g_hudViewHeight;   // 0x0054FA88, 0x0054F8F0
bool *volatile   g_escapeWideBar = &g_graphicsManager.m_splitSideBySide;

extern void __stdcall HudInitModeWidgets(CB3HUDManager *hud);
extern void HudInitMessageWidgets(CB3HUDManager *hud);
extern void __stdcall HudSetAllStates(CB3HUDManager *hud);
extern void HudInitLayoutWidgetsA(CB3HUDManager *hud);
extern void HudInitLayoutWidgetsB(CB3HUDManager *hud);

CB3HUDComponent *g_widgets[4] = { &g_scoreListWidget, &g_distanceWidget, &g_timerWidget, &g_messageWidget0 };
float g_dt;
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
// ---- the driver of hud_010.cpp until q2x (tools/filemerge.py) ----

// 0x1418A0 CSfxPlayer::PlayTimerTick: this=ESI, the volume on the stack (ret 4).
static void (*volatile g_sfxClobber)();
static volatile float g_musicPlayerVolume;
void CSfxPlayer::PlayTimerTick(float volume)
{
    CONV_STACK(volume);
    g_sfxClobber();
    g_musicPlayerVolume = volume;
    m_cooldown = 1;
    m_busy = 1;
}

// esc506: g_textBank's address escapes in the game (Init 0x53ED0 loads it after the m_totalText stores)
void *volatile g_escTextBank = &g_textBank;
CVec2 g_pivot, g_out;
#ifndef KH0
// esc422 (R7d): the CVec2 result of PivotPos aligned HarnessEntry_hud_010's frame, which re-homed Init's this=EBX
// on the stack; the Init calls live in a plain helper with no aligned object.
static __declspec(noinline) void InitWidgets(int i)
{
    switch (i) {
    case 0: g_positionWidget0.Init(0, 1, 1, false, false, false); break;    // 0x52DC2
    case 1: g_positionWidget0.Init(0, 1, 1, true, false, false); break;     // 0x52E3A
    case 2: g_positionWidget1.Init(1, 1, 1, false, false, true); break;     // 0x531C7
    }
}
static __declspec(noinline) void PivotHelper(int i)
{
    g_out = g_hudManager.players[i & 1].PivotPos(g_pivot);          // 0x54922
}
#endif
extern "C" __declspec(dllexport) void HarnessEntry_hud_010(int i)
{
#ifndef KH0
    InitWidgets(i);
#endif
    switch (i) {
#ifdef KH0
    case 0: g_positionWidget0.Init(0, 1, 1, false, false, false); break;    // 0x52DC2
    case 1: g_positionWidget0.Init(0, 1, 1, true, false, false); break;     // 0x52E3A
    case 2: g_positionWidget1.Init(1, 1, 1, false, false, true); break;     // 0x531C7
#endif
    case 3: g_hudManager.players[i & 1].SetState(3); break;                        // 0x279B4
    case 4: g_hudManager.players[0].SetState(1); break;                            // 0x5363A
#ifdef KH0
    case 5: g_out = g_hudManager.players[i & 1].PivotPos(g_pivot); break;          // 0x54922
#else
    case 5: PivotHelper(i); break;
#endif
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
