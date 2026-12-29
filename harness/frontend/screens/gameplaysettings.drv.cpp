// Harness driver for src/frontend/screens/gameplaysettings.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0CB0
#include "core/inobject.h"
#include "screen_standins.h"
#define P23_EF170
#include "p23_standins.h"
#include "frontend/flow.h"
#include "net/netsession.h"
#include "game/savegame.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")

#define g_autoImpactTime IN_OBJECT(g_game, 0x703c, bool *)  // 0x004AE1DC
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
extern int g_onOffTextIds[];
extern int g_manualAutomaticTextIds[];
// esc329: re-escaped g_autoImpactTime (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_04CEscape[] = { &g_options, (void *)krItemTextCentreX, &g_textBank, &g_frontEndShared.m_screen,
                                 &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer, &g_frontEndShared.m_loading,
                                 &g_feFadeDuration, &g_frontEndShared.m_result, &g_frontEndShared.m_pad, g_onOffTextIds, g_manualAutomaticTextIds, g_menuFlowStorage, &g_autoImpactTime };

// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
// 0x1B4230 CStateMachine::Notify: standard (virtual) convention.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}

void CB3MyBurnoutSettingsGameplayPage::Release() {}
CB3MyBurnoutSettingsGameplayPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();
    g_screenMgr.m_myBurnoutSettingsGameplay.Prepare();      // 0x695E3
    CScreen *s = &g_screen;
    s->Update();
    s->Release();
}
