// Stand-ins for the callees of OnlineSettingsOpen (0xB0460), p371_fron. Conventions from convprobe on
// the original (copies of the shapes in C_vt_003ABF94.act.cpp).
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "frontend/widgetmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_opClob)();
static volatile int g_opSink[16];
static CVec4 *volatile g_opAligned16;

unsigned short *g_feTextHeap;
int g_fe_3EB098;
void *volatile g_opEscape[] = { &g_feTextHeap, &g_fe_3EB098 };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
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
bool C_vt_003AB4F0::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_opClob();
    m_style = (char)mode;
    return true;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_opSink[g_opSink[6]];
    g_opClob();
    p[0] = (int)m_0c;
    g_opClob();
    p[1] = (int)m_10;
    return true;
}
// 0xD4700 C_vt_003AB5D0::Func_D4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall OpFast(int a, int b) { g_opSink[8] = a + b; g_opClob(); }
PIN_FUNC(OpFast);
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    OpFast(0, c);
    g_opSink[9] = a + b + ((int *)this)[3];
}
// 0xB1660 Func_B1660: this=EAX (kept in EAX: first read), calls out; holds a 16-aligned frame.
void COnlineScreen3ABF9C::Func_B1660()
{
    g_opSink[10] = (int)this;
    CVec4 al;
    al.x = 1.0f;
    g_opAligned16 = &al;
    g_opClob();
}
