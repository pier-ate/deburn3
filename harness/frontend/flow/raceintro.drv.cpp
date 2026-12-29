// Harness driver for src/frontend/flow/raceintro.cpp.
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;

// 0x722C0 stand-in: this=ECX (copied to EDI), closesItself=AL (copied to BL), b on the stack,
// ret 4; makes a virtual call first.
static void (*volatile g_clob722C0)();
static volatile int g_sink722C0[4];
struct CPinnedHelper { void Touch(); };
void CPinnedHelper::Touch() { g_sink722C0[3] = (int)this; g_clob722C0(); }
typedef void (CPinnedHelper::*PFN_Touch)();
PFN_Touch volatile g_pinTouch = &CPinnedHelper::Touch;
// 0x722C0 CB3ChallengeInfoPage::Open (this=ECX, closesItself=AL, b on the stack, ret 4).
bool CB3ChallengeInfoPage::Open(bool closesItself, bool b)
{
    CB3ChallengeInfoPage *screen = this;
    CONV_STACK(b);
    g_clob722C0();
    screen->m_waitForAccept = b;
    screen->m_closesItself = closesItself;
    g_sink722C0[1] = (int)screen;
    g_clob722C0();
    if (closesItself)
        g_sink722C0[0] = (int)screen;
    for (int i = 0, n = g_sink722C0[2], k = g_sink722C0[3]; i < n; i++) {   // reuses EBX/ESI/EDI
        g_clob722C0();
        g_sink722C0[3] = i + n + k;
    }
    return true;
}

CB3ChallengeInfoState g_state1C8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state1C8;
    s->OnMessage(msg, 0, b, 0);
}
