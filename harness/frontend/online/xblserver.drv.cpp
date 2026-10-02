// Harness driver for src/frontend/online/xblserver.cpp.
#include "frontend/online/screens_xblserver.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_LOBBY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABE44::Slot1() {}
// 0x96520: this=EBX (kept), calls out; two more values live across the calls take ESI and EDI.
void COnlineScreen3ABE44::PollAuth()
{
    int a = g_onlSink[3], b = g_onlSink[4];
    g_onlClob();
    g_onlSink[0] = a + b + m_phase;
    g_onlClob();
    g_onlSink[1] = a - b - m_state;
    g_onlClob();
    g_onlSink[2] = a * b + m_phase;
    g_onlClob();
    g_onlSink[5] = (a ^ b) + m_phase;
}
COnlineScreen3ABE44 g_screen6840;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen6840;
    s->Slot0();
}
