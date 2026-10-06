// Harness driver for src/frontend/screens/C_vt_003ABF14.cpp.
#include "cg1/xnetlink.h"
#include "frontend/screenmgr.h"
#include "core/textbank.h"
#include "core/conv.h"
#define SS_GLOBALS
#define SS_PLAY
#define SS_PROMPTTEXTS
#include "screen_standins.h"

int XNetLinkTakePending(CXNetLink *link);
extern "C" char g_xnetLinkStorage[sizeof(CXNetLink)];
char g_xnetLinkStorage[sizeof(CXNetLink)];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
extern CXNetLink g_xnetLink;

float g_audioTime;
int g_buttonTextIds[10];
CPromptButtons g_promptButtons[16];
void *volatile g_f14Esc[] = { g_buttonTextIds, g_promptButtons, &g_audioTime, &g_xnetLink };

// 0x181C0 CInput::IdleTime: this=EDX, player=AL, float in XMM0.
static void __fastcall IdleSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(IdleSink);
float CInput::IdleTime(char player) { g_ssSink[16] = player; IdleSink(0, (int)this); return g_ssF[0]; }
// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    m_b38 = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
// 0x179D0 CInput::ButtonAPressed: player=AL, edge=BL, this=ESI.
bool CInput::ButtonAPressed(char player, bool edge)
{
    g_ssSink[14] = player;
    g_ssClob();
    g_ssSink[15] = (int)edge + *(int *)this;
    m_b38 = (char)edge;
    return g_ssSink[15] != 0;
}

C_vt_003ABF14 g_screen;
void C_vt_003ABF14::Slot1() { g_ssClob(); }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    CScreen *scr = &g_screen;
    scr->Slot0();
    return XNetLinkTakePending(&g_xnetLink);
}
