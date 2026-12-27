// Harness driver for src/frontend/online/lobbylist.cpp.
#include "frontend/online/lobbylist.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
// g_minusSign (0x3F7B0C) as raw storage so LTCG cannot see its size (the game reads it with a 16-bit load).
extern "C" unsigned short g_minusStorage[2];
unsigned short g_minusStorage[2] = { '-', 0 };
#pragma comment(linker, "/alternatename:?g_minusSign@@3GA=_g_minusStorage")
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (0xA4CB0 302 -> 202; 0xA4BC0 17 -> 44, unpadded either way)
#define ONL_PROMPTTEXTS
#define ONL_WIDGETMGR
#define ONL_INTTOWSTR
#define ONL_SETTEXT_CAD00
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_POLL
#define ONL_CCC90
#define ONL_ERRORTEXT
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_REL_AB5D0
#include "online_standins.h"
#include "common/align.h"

// 0xA4CB0's input queries (as harness/frontend/online/rankings.input.cpp): MenuAccept
// this=ESI player=AL; MenuBack/Up/Down/Pressed10 this=EDX player=AL.
static void (*volatile g_scInClob)();
static void (*volatile g_scInClob2)();
static volatile int g_scInSink[24];
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_scInSink[2] = 1;
    g_scInClob();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}
static void __fastcall ScInMenuSink(int a, int b) { g_scInSink[20] = a + b; g_scInClob2(); }
PIN_FUNC(ScInMenuSink);
bool CInput::MenuBack(char player) { g_scInSink[16] = player; ScInMenuSink(1, (int)this); return g_scInSink[17] != 0; }
// ALIGN_NEED here and in MenuDown (q28x): 0xA4CB0 is a provider (aligned frame) and needs four callees with an aligned object; the two lobby
// slots no longer count since they are virtual.
bool CInput::MenuUp(char player) { ALIGN_NEED(); g_scInSink[16] = player; ScInMenuSink(2, (int)this); return g_scInSink[18] != 0; }
bool CInput::MenuDown(char player) { ALIGN_NEED(); g_scInSink[16] = player; ScInMenuSink(3, (int)this); return g_scInSink[19] != 0; }
bool CInput::MenuPressed10(char player) { g_scInSink[16] = player; ScInMenuSink(4, (int)this); return g_scInSink[21] != 0; }

void CB3OnlineLobbySelectPage::Release() {}
CB3OnlineLobbySelectPage g_screenAC08C;

CB3OnlineLobbySelectPage *volatile g_scrPtr = &g_screenAC08C;
int g_a8Arg;
PIN_FUNC(OnlineListEntryCb);            // 0xA4BC0: registered by address (cdecl)
__declspec(noinline) void ActivateCaller()
{
    g_scrPtr->Activate(g_a8Arg, true);  // 0x6CB27 and four more flow sites
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    ActivateCaller();
    ALIGN_TAKE(g_alignTaken = (void *)&OnlineListEntryCb);   // R7c: the game takes it in aligned mode (pad)
    g_screenAC08C.RefreshCounts();      // this in ESI: called from 0xA4CB0 and the callback
    CScreen *s = &g_screenAC08C;
    s->Update();                         // 0xA4CB0: virtual
}
