// Harness driver for src/frontend/online/C_vt_003ABE04.cpp.
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"
#define FE_STANDIN_PLAY
#include "../fe_standins.h"
#include "online_globals.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_TAGLIB
#define ONL_REPORT
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABE04::Slot1() {}
void COnlineScreen3ABE04::PollList() { g_onlSink[30] = m_state; }   // 0x97B40 (this on the stack)
COnlineScreen3ABE04 g_screen6BE0;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // As Activate (0x977D0) calls it: the title in a local, the persona text in the screen.
    const unsigned short *title = g_textBank->strings[0x42B];
    unsigned short *line = (unsigned short *)g_onlSink[0];
    OnlineFormatPair(&title, line, L"%1 - %2", &g_screen6BE0.m_title);
    CScreen *s = &g_screen6BE0;
    s->Slot0();
}
