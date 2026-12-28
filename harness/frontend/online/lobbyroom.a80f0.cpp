// Stand-ins for 0xA80F0 (online/lobbyroom): the help box layout globals and 0xCED80.
#include "frontend/online/lobbyroom.h"
#include "frontend/onscreenkeyboard.h"
#include "core/conv.h"
static volatile float s_kHelpTextSize[2]; extern const CVec2 kTypingTextSize(s_kHelpTextSize[0], s_kHelpTextSize[1]); static volatile float s_kHelpBoxSize[2]; extern const CVec2 kTypingBoxSize(s_kHelpBoxSize[0], s_kHelpBoxSize[1]); static volatile float s_kHelpBoxPivot[2]; extern const CVec2 kTypingBoxPivot(s_kHelpBoxPivot[0], s_kHelpBoxPivot[1]); static volatile float s_kHelpBoxPosition[2]; extern const CVec2 kTypingBoxPosition(s_kHelpBoxPosition[0], s_kHelpBoxPosition[1]);
void *volatile g_a80f0Escape[] = { 0 };
static void (*volatile g_a80f0Clob)();
static volatile int g_a80f0Sink[4];
// 0xCED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::SetupKeys(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_a80f0Sink[0] = flag;
    g_a80f0Clob();
    g_a80f0Sink[1] = a + b;
}
