// UnicodeToUtf8 (0x1B2B90, src=EAX, dst=ECX) as the real body; Utf8ToUnicode (0x1B2C60, dst=EAX, src=EDX,
// size on the stack) as a stand-in because the real body is not matching yet.
#define Utf8ToUnicode Utf8ToUnicode_real
#define Utf8ToUnicodeChecked Utf8ToUnicodeChecked_real
#include "../../../src/cg1/string/unicode.cpp"
#undef Utf8ToUnicode
#undef Utf8ToUnicodeChecked
#include "core/conv.h"
#include "common/pin.h"
static void (*volatile g_facUClob)();
static volatile int g_facUSink[4];
static const void *volatile g_facUEsc;
static void __fastcall FacUtf8Sink(int a, const char *src) { g_facUSink[0] += *src + a; }
PIN_FUNC(FacUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_facUEsc = dst;
    FacUtf8Sink(1, src);
    g_facUClob();
    g_facUSink[1] += size;
}
