// Harness driver for src/frontend/flow/awards.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define SS_R7B
#define SS_GLOBALS
#define SS_D4700
#include "core/inobject.h"
#include "../screens/screen_standins.h"
#include "../flow/w4a_align.h"
#include "frontend/flow.h"
#include "frontend/posteventpage.h"
#include "common/conv.h"
#include "gamemodes/savestate.h"
#include "frontend/helpbar.h"

extern const unsigned short kFeBlankText[] = L"  ";     // 0x0038E8A8 (screens/autosave.cpp)
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")

#include "frontend/flowscreens.h"
#include "frontend/loadscreen.h"
#include "frontend/online/gameoptions.h"
#include "core/vec4.h"
#include "common/align.h"
extern bool g_showAllAwards;
SProfileUnlocks g_profileCopyB;
SProfileRecord *g_profile;
CFrontEndRequest g_frontEndRequest;
CEventRequest g_eventRequest;
static void (*volatile g_clob)();
static void *volatile g_sink;
// 0x1BE60 ApplyProfile (record=EAX).
void ApplyProfile(SProfileRecord *record) { g_sink = record; g_clob(); }
// 0x5E8C0 CEventRequest::Start (this=EAX).
static void *volatile g_sinkStart;     // own sink: identical bodies fold (ICF) with ApplyProfile
void CEventRequest::Start() { g_sinkStart = this; g_clob(); }
// 0x64BD0 / 0x655A0 / 0x65BF0: the step machines (stack argument, ret 4; each realigns to 16).
// 0x64BD0 FlowStepA: the real body is in src/frontend/flow/awards.cpp (p568).
CB3AwardPresentationState g_state260;
CB3AutoSaveState g_state4D8;
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D
#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4
extern "C" char g_saveFlowStorage[0x40];
extern "C" char g_saveFlowMasterStorage[0x40];
char g_saveFlowStorage[0x40];
char g_saveFlowMasterStorage[0x40];
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=_g_saveFlowStorage")
#pragma comment(linker, "/alternatename:?g_memCardSlave@@3VCStateMachine@@A=_g_saveFlowMasterStorage")
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
// esc312: re-escaped g_gameMode, g_saveFromStart (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_flowEscape2[] = { &g_saveDevice, &g_singleHelp, &g_gameMode, &g_saveFromStart };
// 0x6FCF0 Activate: this=ESI. 0x70400: this=ESI, key=ECX.
bool CB3AutoSavePage::Activate() { g_ssClob(); g_ssSink[0] = (int)this; g_ssClob(); g_ssSink[1] = (int)this; return true; }
void CB3AutoSavePage::OnSaveEvent(int key)
{
    int st = *(int *)((char *)this + 4);
    g_ssSink[2] = g_ssSink[5] << key;
    g_ssClob();
    g_ssSink[3] = st + (int)this;
    g_ssClob();
    g_ssSink[4] = (int)this;
}
void CB3AutoSavePage::Update() {}
void CB3AutoSavePage::Release() {}
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_ssF[11] = width;
    g_ssSink[2] = (int)this + m_layer;
    int x = g_ssSink[12] + 1;
    int y = g_ssSink[12] + 2;
    g_ssClob();
    g_ssSink[13] = x + (int)list + b;
    g_ssSink[14] = y + (int)help->text;
    g_ssClob();
    g_ssSink[15] = x + y + (int)help;
    return true;
}
void CB3HelpBarComponent::Release() { ALIGN_NEED(); g_ssSink[6] = 2; ((CSsPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }
void CB3ProfileMessageBoxComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) {}
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3PromptsComponent::UpdateFrame(int arg) {}
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_showAllAwards
void *volatile g_flowEscape[] = { &g_profileCopyB, &g_frontEndRequest };

struct CFlowCtx2D { char pad00[0x2D]; bool m_toMainMenu; int m_2dPad; int m_2dPad2; };
void FlowPickNext();
void FlowRequestState(CFlowCtx2D *ctx);

// (q10x) The movie screen's tables and lengths (screens/moviescreen.cpp); the lengths are filled at start-up, as in the game.
extern const int kPlayMovieB[5] = { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };
extern const int kPlayTextB[5] = { 0xCA5, 0xCA6, 0xCA7, 0xCA8, 0xCA9 };
extern const int kPlayMovieA[3] = { 0x20, 0x21, 0x22 };
extern const int kPlayTextA[3] = { 0xF90, 0xF90, 0xD3E };
extern const int kPlayHelpA[3] = { 0xC38, 0xC39, 0xF90 };
static volatile float s_movieSeconds[2];
extern const float krEventMovieSeconds = s_movieSeconds[0];
extern const float krIntroMovieSeconds = s_movieSeconds[1];

extern "C" __declspec(dllexport) void HarnessEntry(CFlowCtx2D *ctx)
{
    FlowPickNext();
    FlowRequestState(ctx);
    CState *st = &g_state260;
    st->OnMessage((int)ctx->m_2dPad, 0, (int)ctx->m_2dPad2, 0);
    CState *st2 = &g_state4D8;
    st2->OnMessage((int)ctx->m_2dPad, 0, (int)ctx->m_2dPad2, 0);
}
