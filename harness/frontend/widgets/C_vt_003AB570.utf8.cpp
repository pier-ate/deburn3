// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_u8Clob)();
static volatile int g_u8Sink[4];
static void *volatile g_u8Esc;
static void __fastcall Utf8Sink(int a, const char *src) { g_u8Sink[0] += *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_u8Esc = dst;
    Utf8Sink(1, src);
    g_u8Clob();
    g_u8Sink[1] += size;
}
