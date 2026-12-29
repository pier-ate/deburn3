// Harness driver for src/frontend/flow/yesno.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/b3game.h"
#include "common/conv.h"

static void (*volatile g_clob)();
static volatile int g_sink[8];

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;
void *volatile g_flowEscape[] = { &g_game, &g_screenMgr, &g_menuFlow };

// 0x7B730 CB3NFSConfirmPage::Activate: this on the stack, ret 4.
bool CB3NFSConfirmPage::Activate()
{
    CONV_STACK_THIS();
    g_clob();
    g_sink[0] = (int)this;
    return true;
}

// ---- 0x67EB0 (CB3MyBurnoutExtrasState::OnMessage) callees ----
#include "frontend/carpictures.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "core/textbank.h"
#include "w4a_align.h"

extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_feLoaderStorage[0x300];
char g_feLoaderStorage[0x300];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")

static volatile int g_s7[24];
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
static volatile float s_movieSeconds;
extern const float krIntroMovieSeconds = s_movieSeconds;     // q10x: filled at start-up, as in the game (screens/mainmenuupdate.cpp)
void *volatile g_escape7[] = { &g_textBank, &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared, &g_frontEndShared.m_screen, &g_frontEndShared.m_loading, g_feLoaderStorage, &g_movieState, (void *)&krIntroMovieSeconds,g_widgetMgrStorage };

// 0x63670 CFrontEndShared::Reset: this=EAX.
void CFrontEndShared::Reset() { g_s7[0] = (int)this; g_clob(); }
// 0x154A0 CB3FrontEnd::CloseMovie: this=EDI. 0x152E0 StopMovieSound: this on the stack (ret 4).
// esc77: a later-created callee-saved local takes ESI, so `this` keeps EDI.
void CB3FrontEnd::CloseMovie()
{
    int v = g_s7[21];
    g_clob();
    g_s7[1] = (int)this;
    g_s7[21] = v;
    g_clob();
    g_s7[2] = (int)this;
    g_s7[22] = v;
}
void CB3FrontEnd::StopMovieSound() { CONV_STACK_THIS(); g_s7[3] = (int)this; g_clob(); }
// 0xB9C30 Start: this=ESI, arg on the stack (ret 4). 0xBA100 LayPattern: this=ESI.
void CB3BackgroundComponent::Start(int mode) { CONV_STACK(mode); g_clob(); g_s7[4] = (int)this; g_s7[5] = mode; g_s7[6] = (int)this; }
void CB3BackgroundComponent::LayPattern() { g_clob(); g_s7[7] = (int)this; g_s7[8] = (int)this; }
// 0xD4700: this on the stack, a and b on the stack, c in EDX (ret 0xC).
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    g_s7[9] = a + b + c + (int)this;
    g_clob();
    return true;
}
// 0xC3370: this=ECX, flag=AL.
bool CB3CreditsComponent::Prepare(bool flag) { g_s7[10] = flag; g_s7[11] <<= (int)this; g_clob(); return true; }
// 0xC9240: style=EAX, this=ECX, text on the stack (ret 4).
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_s7[12] = style;
    g_s7[13] <<= (int)this;
    g_clob();
    g_s7[14] = (int)text;
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    int v = g_s7[23];           // esc77: the later local takes ESI, `this` keeps EDI
    g_clob();
    g_s7[15] = (int)this;
    g_s7[23] = v;
    g_clob();
    g_s7[16] = (int)this;
    g_s7[20] = v;
    return true;
}
// 0x782F0 CB3MoviePage::Play: movie=EAX, this and the two ints on the stack (ret 0xC).
bool CB3MoviePage::Play(int movie, int a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_s7[17] = movie;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_s7[18] = (int)this + a + b;
    return true;
}
// 0x7B970 PrepareVideosPage: screen=EAX.
struct SFilmMenu;
bool PrepareVideosPage(SFilmMenu *screen) { g_s7[19] = (int)screen; g_clob(); return true; }

CB3NFSConfirmState g_state2B0;
CB3MyBurnoutExtrasState g_state290;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state2B0;
    s->OnMessage(msg, 0, b, c);
    CState *t = &g_state290;
    t->OnMessage(msg, 0, b, c);
}
