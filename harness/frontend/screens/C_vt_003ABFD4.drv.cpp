// Harness driver for src/frontend/screens/C_vt_003ABFD4.cpp.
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
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "frontend/flow.h"
#include "net/netsession_min.h"
#include "game/input.h"

SGameOptions g_options;
signed char g_audioVolumeA, g_audioVolumeB;
float g_fe_572104[8];
CSnapSession *g_session;
bool g_fe_5A3759;
// esc329: re-escaped g_feFlag_55927D (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_feCurrentScreen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_FD4Escape[] = { &g_options, &g_audioVolumeA, &g_audioVolumeB, g_fe_572104, &g_session,
                                 &g_game.crashSetup2P, &g_fe_5A3759, &g_feFlag_55927F,
                                 &g_feScreenTimer, &g_feScreenPhase, &g_textBank, &g_feCurrentScreen, &g_feFlag_55927D };

// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL).
// esc390: reads through `this` like the game (+0x2E1D0), or LTCG drops the EAX `this` (conv DIFF).
bool CB3Game::IsShowingReplay() { if (!*(int *)((char *)this + 0x2E1D0)) return false; g_ssClob(); return g_ssSink[0] != 0; }
// 0x141B00 / 0x141D20 CSfxPlayer::StartSpeakerTest / StartEffectsTest (this on the stack, ret 4).
void CSfxPlayer::StartSpeakerTest() { CONV_STACK_THIS(); g_ssClob(); }
void CSfxPlayer::StartEffectsTest() { CONV_STACK_THIS(); g_ssClob2(); }

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
void *volatile g_FD4Escape2[] = { g_menuFlowStorage,&g_fe_557838, &g_fe_557A68, &g_fe_557A6C };
// 0x20D40 CPad::Button12: the real body (this=ECX, edge on the stack; keeps ECX).
volatile float g_timeNow;
#include "../../../src/app/app_003.cpp"
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
// 0x1B4230 CStateMachine::Notify: standard (virtual) convention.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}
C_vt_003ABFD4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_screen.Func_82F30((int)g_fe_572104[0]);
    ALIGN_UNTRUSTED_CALL(g_screen.Func_828F0(g_fe_5A3759));
}
