// Harness driver for src/hud/hud_008.cpp (the race-time widget's small members).
#include "common/conv.h"
#include "common/pin.h"
#include "hud/timewidget.h"

static void (*volatile g_fp)();
static volatile int g_sink;
const void *volatile g_esc008[4];

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink008(int a, const char *b) { g_sink = (int)b + a; }
PIN_FUNC(UtfSink008);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_esc008[0] = dst;
    UtfSink008(0, src);
    g_sink = size;
}

// 0x243816 _snprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_esc008[1] = buf;
    g_esc008[2] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_fp();
    return 0;
}
PIN_FUNC(_snprintf);

// 0x520D0: the widget on the stack, the time in XMM0; formats it into the widget's text at +0x40.
void __stdcall ShowRaceTime(CTimeWidget *w, float time)
{
    CONV_STACK(w);
    w->m_shown = time;
    FormatRaceTime(time, (UTF16 *)((char *)w + 0x40));
    g_fp();
}

// CHudWidget's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CHudWidget::SetFade(float t, bool fadeIn, int a, int b) { g_sink = a + b; }
void CHudWidget::Slot2(bool on, int state, int prevState) { g_sink = state; }

CTimeWidget g_timeWidget;

extern "C" __declspec(dllexport) void HarnessEntry(float t, UTF16 *dst)
{
    FormatRaceTime(t, dst);             // 0x520E8 from 0x520D0
    g_timeWidget.Update(t);             // 0x51FE0 is only reached through the vtable
}
