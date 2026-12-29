// Harness driver for src/frontend/screens/screens_013.cpp: the call sites in 0x8F580, and
// 0x6C700 for NameEntryActivate (0x7A4F0).
#define HARNESS_SECOND                  // (q5x) the stand-in headers only declare what the other driver file defines
#include "core/inobject.h"
#include "frontend/menuoption.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/online/boardinput.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "../online/online_standins.h"
#include "common/xmmparam.h"
#include "common/align.h"

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[2][18])  // 0x004CFAD4
void *volatile g_n13Escape[] = { &g_frontEndShared.m_strings.m_next, g_playerNames };
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
static volatile float g_n13F[4];
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    ONL_ALIGNED_FRAME();
    g_onlSink[3] = (int)header;
    g_onlSink[11] = header->numRows;
    g_n13F[0] = centreX;
    XmmBusy1();
    g_n13F[1] = centreX;
    g_onlSink[4] = (int)body + (int)this;
    g_onlClob();
    g_onlSink[5] = (int)this;
    return true;
}
// 0xCD7F0: this=ECX, kept; calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ((COnlPinned *)this)->Touch(); g_onlSink[11] = 1; return true; }
bool __stdcall NameEntryActivate(void *screen);
COption g_items[8];
extern bool g_flag;
bool g_flag;

// esc160: the game's caller 0x6C700 is aligned and aligns for this call; a provider like it.
__declspec(noinline) void NameEntryFromProvider()
{
    ALIGN_PROVIDER();
    NameEntryActivate(&g_screenMgr.m_multiplayerNames);
}

extern "C" __declspec(dllexport) void HarnessEntry_screens_013()
{
    g_items[0].InitAction(0x3C9, 0, 0);
    g_items[1].InitAction(0x3F9, !g_flag, 0);
    NameEntryFromProvider();
}
