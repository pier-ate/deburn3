// Harness driver for src/hud/hud_012.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "cg1/twod.h"
#include "common/align.h"

static void (*volatile g_hudFp)();
volatile int g_hudSink;
const void *volatile g_hudEsc[8];

#include "../../src/cg1/string/string_001.cpp"   // the real WStrFormat (arg4 in EBX)

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink012(int a, const char *b) { g_hudSink = (int)b + a; }
PIN_FUNC(UtfSink012);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_hudEsc[5] = dst;
    UtfSink012(0, src);
    g_hudSink = size;
}

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_hudEsc[6] = buf;
    g_hudEsc[7] = fmt;
    g_hudFp();
    buf[0] = 0;
    return g_hudSink;
}
PIN_FUNC(sprintf);

// CHudWidget's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CHudWidget::SetFade(float t, bool fadeIn, int a, int b) { g_hudSink = a + b; }
void CHudWidget::Slot2(bool on, int state, int prevState) { g_hudSink = state; }

// 0x57040: widget and dt on the stack (ret 8).
void __stdcall StepBarWidget(CBarWidget *widget, float dt)
{
    CONV_STACK(widget);
    CONV_STACK(dt);
    CVec2 v(1.0f, 2.0f);
    g_hudEsc[2] = &v;
    g_hudEsc[0] = widget;
    g_hudSink = (int)dt;
    g_hudFp();
}

// 0x585B0: this=ESI, dt on the stack (ret 4); holds an aligned local.
void CBarWidget::Refresh(float dt)
{
    CONV_STACK(dt);
    CVec4 c;
    c.x = 1.0f;
    g_hudEsc[1] = &c;
    g_hudFp();
    g_hudSink = (int)m_flags + (int)dt;
    g_hudSink = m_anchor;
}

CBarWidget g_barWidget;

CBarGauge g_barGauge;

extern "C" __declspec(dllexport) void HarnessEntry(const int *v, UTF16 *d, const UTF16 *f, const UTF16 **u, float dt)
{
    // 0x5735a: value=EAX, dst/fmt on the stack.
    FormatInt(v, d, f);
    // 0x5798d
    FormatIntUnit(v, d, f, u);
    g_barWidget.Update(dt);             // 0x58380 only through the vtable
    SetBarSlot(v[0], 1, &g_barWidget);  // 0x584F0 from 0x54A1F
    ALIGN_PROVIDER();                   // 0x57FA0 (the caller of 0x583B0) has an `and esp,-8` frame
    PlaceBarGauge(&g_barGauge, &g_barWidget);
}
