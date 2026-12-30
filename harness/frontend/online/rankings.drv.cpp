// Harness driver for src/frontend/online/rankings.cpp.
#include "frontend/online/rankings.h"
#include "frontend/onlineflowscreens.h"
#include "common/align.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_CCC90
#define ONL_POLL
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_LIST_NEXT
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_REL_AB558
#define ONL_REL_AB5D8
#define ONL_FEFREE
#define ONL_SETUP_F0EA0
#include "online_standins.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

void CB3OnlineRecordsDisplayMenuPage::Release() {}
// The buddy client object (0x57C1CC): raw storage, as in the other online drivers.
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")

// Globals of SetupTableData (0xB08A0).
static volatile float g_onlF;
static __declspec(noinline) void OnlIntBusy() { g_onlSink[7]++; }
float g_fe_56F484; float g_fe_56F474; float g_fe_56F42C; float g_fe_56F41C; float g_fe_56F404; 
void *volatile g_escapeB08A0[] = { &g_widgetMgr.m_table.m_active, &g_widgetMgr.m_tableSelect.m_active, &g_widgetMgr.m_tableSelect.m_layer, &g_widgetMgr.m_tableSelect.Raw<void *>(0x14), &g_fe_56F484,
                                   &g_fe_56F42C, &g_fe_56F41C, &g_fe_56F404, &g_fe_56F474 };
// 0xED140 CB3TableComponent::DoRelease: this=ECX; calls out.
void CB3TableComponent::DoRelease() { ((COnlPinned *)this)->Touch(); g_onlSink[8] = 1; }
// 0xECA20 CB3TableComponent::PrepareSplitBackground: this and four pointers on the stack (ret 0x14), calls out.
bool CB3TableComponent::PrepareSplitBackground(const CVec2 *a, const CVec2 *b, const CVec2 *c, const void *d)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    ONL_ALIGNED_FRAME();
    g_onlSink[0] = (int)a + (int)b + (int)c + (int)d;
    g_onlClob();
    return true;
}
// 0xE2880 CB3ScrollBarComponent::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_onlF = height;
    g_onlSink[4] = list->pos << (int)pivot;
    OnlIntBusy();
    g_onlSink[6] = (int)(height + anchor->x);
    g_onlClob();
    return true;
}
// 0xED6C0 CB3TableComponent::FitToText: this on the stack (ret 4), calls out; realigns the frame.
void CB3TableComponent::FitToText() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[9] = 1; g_onlClob(); }
// Globals of SetupRankingData (0xB1EA0): the list widget at 0x554940.

void *volatile g_escapeB06F0[] = { &g_buddyClient };
CB3OnlineRecordsDisplayMenuPage g_screen;
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    // i7t: PollBack 0xB15A0 19 -> 0 (it matched in the whole-program link before): esp stays aligned up to its Play calls, so
    // `pop edi` is not hoisted above the first jne. A model for this TU only: with it in every Play stand-in 32 functions of
    // the other front-end TUs lose their match (the game's 0x141010 is no W function).
    ALIGN_NEED();
    g_onlSink[20] = (int)bank;
    g_onlClob();
    g_onlSink[21] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xB0460: called from the flow handlers (aligned callers) with all arguments on the stack.
static __declspec(noinline) void OpenHelper(int mode, CgsID v)
{
    ALIGN_PROVIDER();
    PrepareRecordsDisplayPage(&g_screen, mode, v);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    OpenHelper(g_onlSink[1], *(CgsID *)&g_onlSink[2]);
    g_screen.ShowResultPrompt(0);
    g_screen.ShowResultPrompt(1);
    CScreen *vs = &g_screen;
    vs->Update();
    g_screen.PollBack();
    g_screen.RequestOwnRank();
    g_screen.OpenMenu();
    static UTF16 s_rankText[64];
    FormatRankField(g_screen.m_phase, s_rankText, g_screen.m_name[0]);
}
