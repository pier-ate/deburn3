// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_u8Clob)();
static volatile int g_u8Sink[4];
static void *volatile g_u8Esc;
static void __fastcall Utf8Sink(int a, const char *src) { g_u8Sink[0] += *src + a; }
PIN_FUNC(Utf8Sink);
#define UTF8_REAL_XMM_CLOBBER
#include "cg1/string/utf8_real.h"     // esc186: the real leaf body (was Utf8Sink + g_u8Clob)
