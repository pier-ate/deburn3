// Harness driver for src/frontend/screens/yesno.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_POLL
#define SS_PLAY
#include "screen_standins.h"

CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
// esc284: g_promptButtons unescaped (game: R283 W0 A0): void *volatile g_p19Escape[] = { g_promptButtons};

// Every callee of the original is an aligned (NEED) callee.
void CFrontEndShared::Reset() { ALIGN_NEED(); char *data = (char *)this; data[0] = 0; data[1] = 0; g_ssClob(); }
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    ALIGN_NEED();
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    g_ssSink[12] = flag;
    g_ssSink[13] = (int)this;
    g_ssClob();
    g_ssSink[14] = prompt + (int)text + (int)button1 + (int)button2 + style;
    return true;        // esc618: the game ends `mov al,1`
}
// 0xD1440 CB3ProfileMessageBoxComponent::Release / 0xD5AD0 CB3PromptsComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) {}
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3PromptsComponent::UpdateFrame(int arg) {}

// 0x17810: this=EDX, player=AL, returns AL.
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[17] != 0; }
void CB3NFSConfirmPage::Release() {}
CB3NFSConfirmPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screen.Activate();    // 0x67E9E: push 0x55A380
    g_screen.CB3NFSConfirmPage::Update();
}
