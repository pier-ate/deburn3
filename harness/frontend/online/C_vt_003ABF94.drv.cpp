// Harness driver for src/frontend/online/C_vt_003ABF94.cpp.
#include "frontend/online/screens_C_vt_003ABF94.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_CDDD0
#define ONL_POLL
#define ONL_CCC90
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

CFeTexDict g_feTexDict;
CBuddyClient g_buddyClient;
int g_fe_555994;
CFeSpriteDef *g_fe_55599C;
bool g_fe_5559A4;
const CVec2 g_feListPivot = CVec2(0.5f, 0.0f);
const CVec2 g_feListAnchor = CVec2(600.0f, 112.0f);
// These sit inside widgets whose addresses escape (recipe 7).
void *volatile g_lstEscape[] = { &g_fe_555994, &g_fe_55599C, &g_fe_5559A4, &g_buddyClient };

void COnlineScreen3ABF94::Slot0() {}
void COnlineScreen3ABF94::Slot1() {}
COnlineScreen3ABF94 g_screen;
// The callbacks' addresses are taken by the lobby code (cdecl, kept).
void (*volatile g_cbKeep2[])(bool, COnlineScreen3ABF94 *) = { LobbyPromptCb2, LobbyPromptCb7 };
void (*volatile g_cbKeep[])(bool) = { LobbyPromptCb0, LobbyPromptCb1, LobbyPromptCb3, LobbyPromptCb4, LobbyPromptCb5, LobbyPromptCb6 };

void AlignedCaller(int n)
{
    ONL_ALIGNED_FRAME();
    g_screen.AddEntry(0x4e, 0xf, false);
    g_screen.EnterBrowse();
    g_screen.PollDialog4();
    g_screen.PollDialog8();
    g_screen.PollDialog14();
    g_screen.CloseBusyDialog();
    LobbyPromptCb0(n != 0); LobbyPromptCb1(n != 0); LobbyPromptCb3(n != 0); LobbyPromptCb4(n != 0);
    LobbyPromptCb5(n != 0); LobbyPromptCb6(n != 0);
    LobbyPromptCb2(n != 0, &g_screen); LobbyPromptCb7(n != 0, &g_screen);
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);        // other callers of the aligned callees
    g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(3, g_textBank->strings[n], 0, true);
    g_screen.AddEntry(0x1e, 6, false);
    g_screen.EnterBrowse();
    g_screen.CloseBusyDialog();
    g_screen.PollDialog4();
    LobbyPromptCb0(n == 2); LobbyPromptCb1(n == 2); LobbyPromptCb3(n == 2); LobbyPromptCb4(n == 2);
    LobbyPromptCb5(n == 2); LobbyPromptCb6(n == 2);
    LobbyPromptCb2(n == 2, &g_screen); LobbyPromptCb7(n == 2, &g_screen);
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ONL_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
}
