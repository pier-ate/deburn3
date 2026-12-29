// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/creategame.cpp.
#include "frontend/online/creategame.h"
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_POLL
#define SS_PLAY
#define SS_PROMPTTEXTS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "../screens/screen_standins.h"
#include "textpanel_stubs.h"            // match_m26: 0x98BC0 expands the ShowTextPanel twin
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

// 0xCCC90 CB3MessageBoxComponent::DoRelease: this=ECX; calls out.
void CB3MessageBoxComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[14] = 1; }

// 0xD0120 CB3OnScreenKeyboardComponent::SetAllowableCharacters: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value) { g_ssSink[16] = value; g_ssSink[17] = (int)this; g_ssClob(); }
// 0xD0020 CB3OnScreenKeyboardComponent::SetTextUtf8: this and flag on the stack (ret 8), text=EDX.
static void __fastcall SsUtf8Sink(int a, const char *text) { g_ssSink[18] = a + *text; }
PIN_FUNC(SsUtf8Sink);
void CB3OnScreenKeyboardComponent::SetTextUtf8(const char *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    SsUtf8Sink(1, text);
    g_ssSink[19] = flag + (int)this;
    g_ssClob();
}
// 0x98BC0: this=EAX, ECX unused, calls out (the tail of 0x988D0).
// 0x988D0's callees.
#include "common/xmmparam.h"
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
CB3Game *volatile g_raceEsc = &g_game;
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
int g_buttonTextIds[10];
CPromptButtons g_promptButtons[8];
void *volatile g_promptEsc[] = { g_promptButtons };
void *volatile g_fe572104Esc = (void *)krItemTextCentreX;
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    SS_ALIGNED_FRAME();
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[6] = item + on;
    g_ssClob();
}
void CB3OnlineGameCreateOptionsPage::Release() {}
// Activate (0x98050) callees.
extern "C" char g_netSessionStorageBE54[0x30E00];
char g_netSessionStorageBE54[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorageBE54")
void *volatile g_be54Esc[] = { &g_frontEndShared.m_strings.m_next, g_netSessionStorageBE54, &g_frontEndShared.m_screen, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_loading, &g_textBank };
// 0xCD7F0: this=ECX (kept), calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ((CSsPinned *)this)->Touch(); g_ssSink[10] = 1; return true; }
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    SS_ALIGNED_FRAME();
    g_ssSink[3] = (int)header;
    g_ssSink[11] = header->numRows;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[4] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[5] = (int)this;
    return true;
}
CB3OnlineGameCreateOptionsPage g_screenKeyboard;

void AlignedCaller(int n)
{
    SS_ALIGNED_FRAME();
    if (n == 0)
        g_screenKeyboard.PollMessage();     // called from Update's state handler (0x983BA)
    else
        g_screenKeyboard.CloseKeyboard();     // called by the online flow (0x6D2AA, this in EAX)
}
void AlignedCaller2(int n)
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_onScreenKeyboard.Show(true, n);       // another of CDDD0's many callers
    g_screenKeyboard.CloseKeyboard();
    g_screenKeyboard.PollMessage();
}
static __declspec(noinline) void HarnessAligned(int n)
{
    SS_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    CScreen *s = &g_screenKeyboard;
    s->Update();
}
static __declspec(noinline) void Call989F0()
{
    g_screenKeyboard.OnKeyboardDone();      // 0x6D292 (this in EDI): not an aligned frame
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    HarnessAligned(n);
    Call989F0();
    g_screenKeyboard.Activate();
}
