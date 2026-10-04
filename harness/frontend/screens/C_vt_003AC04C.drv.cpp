// Harness driver for src/frontend/screens/C_vt_003AC04C.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0CB0
#include "screen_standins.h"
#define P23_EF170
#include "p23_standins.h"
#include "frontend/flow.h"
#include "net/netsession_min.h"
#include "game/savegame.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")

SGameOptions g_options;
bool  g_hudShowIcon;
float g_fe_572104[8];
int   g_fe_3EAFE4[4];
int   g_fe_3EAFEC[4];
CNetEventSink *g_netEventSink;
int   g_netEventArg;
void *volatile g_04CEscape[] = { &g_options, &g_hudShowIcon, g_fe_572104, &g_textBank, &g_feCurrentScreen,
                                 &g_feFlag_55927F, &g_feScreenPhase, &g_feScreenTimer, &g_feFlag_55927D,
                                 &g_fe_557838, &g_fe_557A68, &g_fe_557A6C, g_fe_3EAFE4, g_fe_3EAFEC, &g_netEventSink };

// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
// 0x1B4230 CStateMachine::Notify: standard (virtual) convention.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}
void CNetEventSink::OnEvent(int kind, int arg, int code, int value) { g_ssSink[11] = kind + arg + code + value; }

void C_vt_003AC04C::Slot1() {}
C_vt_003AC04C g_screen;
CNetEventSink g_sinkObj;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();
    g_screenMgr.m_s18B4.Func_84E20();      // 0x695E3
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
