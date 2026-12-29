// Stand-ins for the callees of PrepareRecordsDisplayPage (0xB0460), p371_fron. Conventions from convprobe on
// the original (copies of the shapes in friendslist.act.cpp).
#include "frontend/online/rankings.h"
#include "frontend/widgetmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_opClob)();
static volatile int g_opSink[16];
static CVec4 *volatile g_opAligned16;

extern int g_rankingsCaptionIds[5];     // (b6x) g_rankingsValueCaptionId is its [1]
void *volatile g_opEscape[] = { &g_frontEndShared.m_strings.m_next, &g_rankingsCaptionIds };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_opSink[3] = style;
    g_opSink[4] = (int)this;
    g_opClob();
    g_opSink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_opClob();
    m_style = (char)mode;
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_opSink[g_opSink[6]];
    g_opClob();
    p[0] = (int)m_upperPanel;
    g_opClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
// 0xD4700 CB3PromptsComponent::Prepare: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall OpFast(int a, int b) { g_opSink[8] = a + b; g_opClob(); }
PIN_FUNC(OpFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    ALIGN_NEED();
    OpFast(0, c);
    g_opSink[9] = a + b + ((int *)this)[3];
    return true;
}
