// Harness driver for src/cg1/string/string_001.cpp.
#include "cg1/wstring.h"

int g_sink;
UTF16 g_buf[4][0x80];
const UTF16 *g_text[8];

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessCopies(int i)
{
    WStrCopy(g_buf[0], g_text[0]);
    WStrCopy(g_buf[1], g_text[i]);
    g_sink += *WStrNCpy(g_buf[2], g_text[1], 0x20);
    WStrNCpy(g_buf[3], g_text[2], i);
    WStrCat(g_buf[0], g_text[3]);
    WStrCat(g_buf[1], g_text[4]);
    WStrNCat(g_buf[2], 0x40, g_text[5]);
    WStrNCat(g_buf[3], i, g_text[6]);
}
#pragma inline_depth()

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessNumbers(unsigned v, int digits, UTF16 sep)
{
    UTF16 tmp[0x20];
    IntToWStr(tmp, v, 0, 0);
    g_sink += tmp[0];
    UTF16 *end = IntToWStr(g_buf[0], v, digits, sep);
    g_sink += (int)end;
    IntToWStr(g_buf[1], v + 1, 2, ',');
}
#pragma inline_depth()

// 0x2C0B8: caller-pop, fifth string in EBX.
extern "C" __declspec(dllexport) void HarnessFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *a)
{
    WStrFormat(dst, fmt, g_text[0], a, 0, 0);
    WStrFormat(g_buf[0], fmt, a, 0, 0, 0);
    g_sink += *WStrFormat(g_buf[1], g_text[1], g_text[2], g_text[3], g_text[4], g_text[5]);
}

// The game has 27 WStrNCpy, 27 WStrNCat and 65 IntToWStr call sites.
struct CWideSlot { UTF16 s[0x20]; };
CWideSlot g_w[32];
#define NCPY(n) WStrNCpy(g_w[n].s, g_text[n & 7], 0x20)
#define NCAT(n) WStrNCat(g_w[n].s, 0x20, g_text[n & 7])
#define ITOW(n) IntToWStr(g_w[n].s, (unsigned)g_text[n & 7], n & 3, 0)
#define X8(M, b) M(b); M(b + 1); M(b + 2); M(b + 3); M(b + 4); M(b + 5); M(b + 6); M(b + 7)
extern "C" __declspec(dllexport) void HarnessManyCallers()
{
    X8(NCPY, 0); X8(NCPY, 8); X8(NCPY, 16);
    X8(NCAT, 0); X8(NCAT, 8); X8(NCAT, 16);
    X8(ITOW, 0); X8(ITOW, 8); X8(ITOW, 16); X8(ITOW, 24);
}

// Callers under register pressure, like the game's big frontend functions.
extern "C" __declspec(dllexport) int HarnessPressure(int a, int b, int c, int d)
{
    int s = 0;
    for (int i = 0; i < a; i++) {
        int x = b * i, y = c ^ i, z = d + i, w = a - i;
        WStrNCpy(g_w[i & 31].s, g_text[i & 7], x);
        WStrNCat(g_w[(i + 1) & 31].s, y, g_text[(i + 2) & 7]);
        IntToWStr(g_w[(i + 3) & 31].s, z, w, (UTF16)x);
        s += x + y + z + w;
    }
    return s;
}

// 0xEB35C, 0xEB415: the front end compares two names
extern "C" __declspec(dllexport) void HarnessCompare(const UTF16 *a, const UTF16 *b)
{
    if (WStrCmp(a, b) == 0)
        g_sink += 1;
    if (WStrCmp(g_text[0], b) < 0)
        g_sink += 2;
}
