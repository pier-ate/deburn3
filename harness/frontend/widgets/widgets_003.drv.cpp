// Harness driver for src/frontend/widgets/widgets_003.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "common/conv.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CTextBank     *g_textBank;
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];

// 0xCBE40 stand-in: this=ECX, flag=AL, five stack arguments, ret 0x14.
static void (*volatile g_clobCBE40)();
static volatile int g_sinkCBE40[4];
struct CPinnedCBE40 { void Touch(); };
void CPinnedCBE40::Touch() { g_sinkCBE40[3] = (int)this; g_clobCBE40(); }
typedef void (CPinnedCBE40::*PFN_TouchCBE40)();
PFN_TouchCBE40 volatile g_pinTouchCBE40 = &CPinnedCBE40::Touch;
bool C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    g_sinkCBE40[0] = flag;
    ((CPinnedCBE40 *)this)->Touch();
    g_sinkCBE40[1] = prompt + (int)text + (int)button1 + (int)button2 + style;
    return true;        // esc618: the game ends `mov al,1`
}

extern "C" __declspec(dllexport) void HarnessEntry(int id, const unsigned short *t)
{
    // 0x75E8D: text from the text bank, style 0xF, flag 0
    g_widgetMgr.m_w0E70.SetPrompt(3, g_textBank->strings[id], 0xF, false);
    // 0x88466
    g_widgetMgr.m_w0E70.SetPrompt(8, t, 1, false);
}
