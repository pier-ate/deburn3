// Harness driver for src/frontend/screens/soundoptions.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#define P23_EF170
#include "p23_standins.h"
#include "game/savegame.h"
#include "app/feloadtask.h"
#include "audio/sfxplayer.h"
#include "game/eventrequest.h"
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "frontend/flow.h"
#include "net/netsession.h"
#include "game/input.h"

static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_FD4Escape[] = { &g_options, &g_optionMusicVolume, &g_effectsVolume, (void *)krItemTextCentreX, &g_session,
                                 &g_game.crashSetup2P, &g_onlineStage, &g_frontEndShared.m_startFlag,
                                 &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_textBank, &g_frontEndShared.m_screen, &g_frontEndShared.m_loading };

// 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL).
// esc390: reads through `this` like the game (+0x2E1D0), or LTCG drops the EAX `this` (conv DIFF).
bool CB3Game::IsCrashMode() { if (!*(int *)((char *)this + 0x2E1D0)) return false; g_ssClob(); return g_ssSink[0] != 0; }
// 0x141B00 / 0x141D20 CSfxPlayer::StartSpeakerTest / StartEffectsTest (this on the stack, ret 4).
void CSfxPlayer::StartSpeakerTest() { CONV_STACK_THIS(); g_ssClob(); }
void CSfxPlayer::StartEffectsTest() { CONV_STACK_THIS(); g_ssClob2(); }

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void *volatile g_FD4Escape2[] = { g_menuFlowStorage,&g_feFadeDuration, &g_frontEndShared.m_result, &g_frontEndShared.m_pad };
// 0x20D40 CPad::StartButton: the real body (this=ECX, edge on the stack; keeps ECX).
#include "../../../src/app/paddriving.cpp"
// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
// 0x1B4230 CStateMachine::Notify: standard (virtual) convention.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}
CB3MyBurnoutSettingsAudioPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Update();
    s->Release();
    g_screen.ShowRowValue((int)krItemTextCentreX[0]);
    ALIGN_UNTRUSTED_CALL(g_screen.Prepare(g_onlineStage));
}
