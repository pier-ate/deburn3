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
#include "common/align.h"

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
static void (*volatile g_brClob)();
// 0x141440 CSfxPlayer::Func_141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_feSink[5] = m_enabled; g_brClob(); }
// 0x932B0: this=EAX, calls out.
void COnlineScreen3ABF94::Func_932B0() { g_feSink[6] = m_state; g_brClob(); }
void COnlineScreen3ABF94::Slot1() {}
COnlineScreen3ABF94 g_screen;
COnlineScreen3ABF94 *volatile g_scrPtr = &g_screen;
// The callbacks' addresses are taken by the lobby code (cdecl), which runs in aligned mode (R7c): take them in
// an aligned-entry helper, not in a static initialiser.

void AlignedCaller(int n)
{
    ONL_ALIGNED_FRAME();
    g_screen.AddEntry(0x4e, 0xf, false);
    g_screen.EnterBrowse();
    g_screen.PollDialog4();
    g_screen.PollDialog8();
    g_screen.PollUninvitePrompt();
    g_screen.PollDialog14();
    g_screen.CloseBusyDialog();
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
}
__declspec(noinline) void PlainCaller()
{
    COnlineScreen3ABF94 *s = g_scrPtr;
    s->PollBrowseInput();
    g_brClob();
    s->AddEntry(1, 2, true);
}
__declspec(noinline) void PromptCaller()
{
    ALIGN_PROVIDER();
    COnlineScreen3ABF94 *s = g_scrPtr;
    s->PollBlockPrompt();
    s->PollInvitePrompt0();
    s->PollInvitePrompt1();
    s->PollInvitePrompt2();
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ALIGN_UNTRUSTED_CALL(PlainCaller());
    ALIGN_UNTRUSTED_CALL(PromptCaller());
    ONL_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    ALIGN_TAKE((g_alignTaken = (void *)&LobbyPromptCb0, g_alignTaken = (void *)&LobbyPromptCb1,
                g_alignTaken = (void *)&LobbyPromptCb3, g_alignTaken = (void *)&LobbyPromptCb4,
                g_alignTaken = (void *)&LobbyPromptCb5, g_alignTaken = (void *)&LobbyPromptCb6,
                g_alignTaken = (void *)&LobbyPromptCb2, g_alignTaken = (void *)&LobbyPromptCb7));
}
