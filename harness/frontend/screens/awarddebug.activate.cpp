// Stand-ins for C_vt_003ABFBC::Activate (0x7ADF0; p211_fe): shapes copied from C_vt_003AC03C.drv.cpp
// and screens_010.drv.cpp. The callees 0xB9620, 0xC9240, 0xD3AF0 hold 8/16-aligned frames (ALIGN_NEED).
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

static void (*volatile g_adClob)();
static void (*volatile g_adClob2)();
static volatile int g_adSink[32];
static CVec4 *volatile g_adAligned;

CFeFade g_feFade;
void *g_feCurrentScreen;
float g_feScreenTimer;
int g_feScreenPhase;
bool g_feFlag_55927D;
bool g_feFlag_55927F;
CTextBank *g_textBank;
unsigned short *g_feTextHeap;
float g_fe_56B3D8;
void *volatile g_adEscape[] = { &g_feCurrentScreen, &g_feFlag_55927D, &g_feFlag_55927F, &g_feScreenTimer,
                                &g_feScreenPhase, &g_textBank, &g_feTextHeap, &g_fe_56B3D8 };

// 0x63670: this=EAX, calls out.
void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_adClob(); }

// 0xB9620: this and mode on the stack, ret 8.
bool C_vt_003AB4F0::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_adClob();
    m_style = (char)mode;
    return true;
}
// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_adSink[3] = style;
    g_adSink[4] = (int)this;
    g_adClob();
    g_adSink[5] = (int)text;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall AdSinkFast(int a, int b) { g_adSink[8] = a + b; g_adClob2(); }
PIN_FUNC(AdSinkFast);
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    AdSinkFast(0, c);
    g_adSink[9] = a + b + (int)this;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_adSink[g_adSink[6]];
    g_adClob();
    p[0] = (int)m_0c;
    g_adClob();
    p[1] = (int)m_10;
    return true;
}
// 0xF0EA0: this=ESI, flag=CL, eight stack arguments, ret 0x20.
void C_vt_003AB558::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    CVec4 av; av.x = 1.0f;
    g_adAligned = &av;
    g_adSink[26] = 1 << flag;
    g_adClob();
    char *p = (char *)this;
    g_adSink[27] = p[8] + p[9];
    g_adSink[29] = p[10];
    g_adSink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack, caller-pop.
static volatile int g_adU8Sink;
static UTF16 *volatile g_adU8Dst;
static void __fastcall AdUtf8Sink(int a, const char *src) { g_adU8Sink += *src + a; }
PIN_FUNC(AdUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_adU8Dst = dst;
    AdUtf8Sink(1, src);
    g_adClob2();
    g_adU8Sink += size;
}
// 0x7B320: this=ESI (kept), calls out; changes EBP in the original.
void C_vt_003ABFBC::BuildItems()
{
    ALIGN_NEED();
    g_adClob();
    g_adSink[10] = m_04;
    g_adSink[11] = m_texts[0] ? 1 : 0;
}
