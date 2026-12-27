// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/twoplayernames.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_PLAY
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_F0CB0
#include "screen_standins.h"
#include "game/savegame.h"

// 0xB9620 CB3BackgroundComponent::Open (this and mode on the stack, ret 8; aligned callee).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0xD0890 CB3ProfileMessageBoxComponent::Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int a, const unsigned short *text, int b, bool c)
{
    ALIGN_NEED();
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    int p = g_ssSink[8];
    int q = g_ssSink[9];
    m_active = true;
    m_0B = false;
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
    return true;
}
// 0xD1660 CB3ProfileMessageBoxComponent::GetAnswer: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    int w = g_ssSink[20];
    g_ssClob();
    g_ssSink[17] = (int)this;
    g_ssSink[21] = w;
    g_ssClob();
    g_ssSink[19] = (int)this + a;
    g_ssSink[22] = w + 1;
    g_ssSink[23] = w + 2;
    return g_ssSink[18] + b;
}
void CB3ProfileMessageBoxComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) { g_ssClob(); }
void CB3PromptsComponent::Release() { g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3PromptsComponent::UpdateFrame(int arg) { g_ssClob(); }
void CB3MyBurnoutAutoSavePage::Release() { g_ssClob(); }
CB3MyBurnoutAutoSavePage g_screen05C;
void CB3MultiplayerNamesPage::Release() { g_ssClob(); }
CB3MultiplayerNamesPage g_screen;
volatile int g_drvSink;

void AlignedCaller(int n)
{
    SS_ALIGNED_FRAME();
    // 0x6C62D: this=ESI.  0x6C64B and 0x7A8B7: this=EAX.
    if (n == 0)
        g_screen.StoreName();
    else
        g_screen.HideKeyboard();
}
void AlignedCaller2(int n)
{
    SS_ALIGNED_FRAME();
    g_screen.HideKeyboard();
    g_screen.StoreName();
}
__declspec(noinline) void CallScreen05C()
{
    CScreen *sc = &g_screen05C;
    sc->Update();
    sc->Release();
    g_screen05C.Activate();
}
static void (*volatile g_call05C)() = &CallScreen05C;   // data-only reference: no aligned entry
// 0x7A6C0 is reached only through the vtable (slot 0 of CB3MultiplayerNamesPage).
__declspec(noinline) void CallScreenFDC()
{
    CScreen *sc = &g_screen;
    sc->Update();
    sc->Release();
}
static void (*volatile g_callFDC)() = &CallScreenFDC;
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    g_call05C();
    g_callFDC();
    AlignedCaller(n);
    AlignedCaller2(n);
}
