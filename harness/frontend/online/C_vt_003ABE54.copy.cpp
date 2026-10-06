// Stand-ins for src/frontend/online/C_vt_003ABE54.cpp's string callees (p232_fe; 0x989F0).
// UnicodeToUtf8 (0x1B2B90, src=EAX, dst=ECX): the real body gives the real convention.
#define Utf8ToUnicode Utf8ToUnicode_realBody   // the stand-in below owns the real name (convention only)
#include "../../../src/cg1/string/unicode.cpp"
#undef Utf8ToUnicode

#include "cg1/wstring.h"
// 0x1B2E20 WStrNCpy (dst=EAX, src=ECX, size on the stack, caller-pop): the real body (src/cg1/string/string_001.cpp).
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_cpClob)();
static volatile int g_cpSink[4];
static void *volatile g_cpEsc;
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall CpUtf8Sink(int a, const char *src) { g_cpSink[0] += *src + a; }
PIN_FUNC(CpUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_cpEsc = dst;
    CpUtf8Sink(1, src);
    g_cpSink[1] = size;
    g_cpClob();
}
