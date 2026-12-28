// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/reportplayer.cpp.
#include "core/inobject.h"
#include "frontend/online/reportplayer.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"
#define FE_STANDIN_PLAY
#include "../fe_standins.h"
#include "online_globals.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_TAGLIB
#define ONL_REPORT
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "common/align.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

void CB3OnlineFeedbackPage::Release() {}
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
static volatile float g_pollF[2];
void *volatile g_pollListEscape[] = { &g_singleHelp };
// 0xCA090 CB3HelpBarComponent::SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    g_pollF[0] = width;
    g_onlSink[23] = (int)this + m_layer;
    int x = g_onlSink[24] + 1;
    int y = g_onlSink[24] + 2;
    g_onlClob();
    g_onlSink[25] = x + (int)list + b;
    g_onlSink[26] = y + (int)help->text;
    g_onlClob();
    g_onlSink[27] = x + y + (int)help;
    return true;
}
// 0xCAD90 CB3HelpBarComponent::Release (virtual slot 1, called directly): this=ECX.
void CB3HelpBarComponent::Release() { ((COnlPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_onlSink[29] = arg; }
CB3OnlineFeedbackPage g_screen6BE0;

// 0x977D0: persona=EAX, this and mode on the stack (ret 8); callers hold 8-aligned frames.
static __declspec(noinline) void CallActivate()
{
    ALIGN_PROVIDER();
    g_screen6BE0.Activate((const unsigned short *)g_onlSink[1], g_onlSink[2]);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CallActivate();
    // As Activate (0x977D0) calls it: the title in a local, the persona text in the screen.
    const unsigned short *title = g_textBank->strings[0x42B];
    unsigned short *line = (unsigned short *)g_onlSink[0];
    OnlineFormatPair(&title, line, L"%1 - %2", &g_screen6BE0.m_personaText);
    CScreen *s = &g_screen6BE0;
    s->Update();
}
