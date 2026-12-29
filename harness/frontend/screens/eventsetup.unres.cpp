// esc350: callees of 0x8C920 that were unresolved in this TU's link (tools/unresaudit.py MISSING: an unresolved
// callee is an opaque cdecl call to the image base, so its register params went on the stack). Shapes as
// harness/frontend/online/messagereply.state1.cpp and harness/frontend/flow/awards.stepb.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_ufClob)();
static volatile int g_ufSink[16];

static void __fastcall UfSinkFast(int a, int b) { g_ufSink[8] = a + b; g_ufClob(); }
PIN_FUNC(UfSinkFast);

// 0x63670 CFrontEndShared::Reset: this=EAX.
void CFrontEndShared::Reset() { g_ufSink[0] = (int)this; g_ufClob(); }
// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_ufSink[3] = style;
    g_ufSink[4] = (int)this;
    g_ufClob();
    g_ufSink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ufClob();
    m_style = (char)mode;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    UfSinkFast(0, c);
    g_ufSink[9] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_ufSink[g_ufSink[6] & 3];
    g_ufClob();
    p[0] = (int)m_upperPanel;
    g_ufClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
