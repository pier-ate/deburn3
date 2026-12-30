// Harness driver for src/frontend/online/nameentry.cpp.
// HARNESS-LINK: /d2:"-inlT90 -inlfcsw40"
#include "frontend/online/nameentry.h"
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_PLAY
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_CDDD0
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_POLL
#define ONL_CCC90
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_ERRORTEXT
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

void CB3OnlineDupNameMenuPage::Release() {}
CB3OnlineDupNameMenuPage g_screenA, g_screenB;
// g_menuFlow is a member of a bigger object in the game: raw storage.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void *volatile g_abfacEscape[] = { g_menuFlowStorage };

// CDDD0 holds an aligned local, so its callers keep the stack aligned (the dead push ecx slot;
// wave3-frontend-2 rule 4): it needs at least two aligned caller functions.
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenA.CloseKeyboard();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_onScreenKeyboard.Show(true, n);
    g_screenB.CloseKeyboard();
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    AlignedCaller1();
    AlignedCaller2(n);
    g_screenB.ConfirmName();
    g_screenA.Activate(n != 0, n > 3);
    CScreen *s = &g_screenA;
    s->Update();
}
