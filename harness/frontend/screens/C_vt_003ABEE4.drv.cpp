// Harness driver for src/frontend/screens/C_vt_003ABEE4.cpp.
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/pin.h"
#include "cg1/unicode.h"
#include <stdio.h>

CTextBank *g_textBank;
static void (*volatile g_clob7BDD0)();
static volatile int g_sink7BDD0[4];
// 0x243215 sprintf (CRT; cdecl, outside LTCG).
static void *volatile g_crtEsc[8];
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_crtEsc[0] = buf;
    g_crtEsc[1] = (void *)fmt;
    g_clob7BDD0();
    buf[0] = 0;
    return g_sink7BDD0[2];
}
PIN_FUNC(sprintf);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8Sink(int a, const char *b) { g_sink7BDD0[3] = (int)b + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[2] = dst;
    Utf8Sink(0, src);
    g_clob7BDD0();
    g_sink7BDD0[0] = size;
}

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short *buf, int value, int id)
{
    FormatBankText(buf, value, id);
    FormatTextArgs((const int *)g_sink7BDD0[0], buf, (const unsigned short *)g_sink7BDD0[1], (const int *)g_sink7BDD0[2]);
}
