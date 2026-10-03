// Harness driver for src/cg1/string/unicode.cpp.
#include "cg1/unicode.h"

#ifndef U2U
#define U2U(dst, src, size) Utf8ToUnicode(src, dst, size)
#endif

int g_sink;
extern "C" __declspec(dllexport) int HarnessEntry(const char *text, const UTF16 *wide, char *nameOrNull)
{
    char  narrow[0x64];
    UTF16 buf[0x100];
    UnicodeToUtf8(wide, narrow, 0x64);                  // 0x6D8F8
    g_sink += narrow[0];
    U2U(buf, text, 0x100);                              // 0x1417F
    g_sink += buf[0];
    int r = Utf8ToUnicodeChecked(*nameOrNull ? nameOrNull : "?", buf, 0x10);  // 0xBC796
    return r + buf[1];
}

// Utf8ToUnicode has 100 callers and Utf8ToUnicodeChecked 13; most push a constant size.
struct CTextSlot { UTF16 text[0x40]; };
CTextSlot g_slots[16];
const char *g_names[16];
#define CALL(n) U2U(g_slots[n].text, g_names[n], 0x40 - n)
#define CALLC(n) Utf8ToUnicodeChecked(g_names[n], g_slots[n].text, 0x40 - n)
extern "C" __declspec(dllexport) void HarnessMoreCallers()
{
    CALL(0); CALL(1); CALL(2); CALL(3); CALL(4); CALL(5);
    CALL(6); CALL(7); CALL(8); CALL(9); CALL(10); CALL(11);
    g_sink += CALLC(12);
    g_sink += CALLC(13);
    g_sink += CALLC(14);
}
