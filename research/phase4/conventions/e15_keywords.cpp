// E15: explicit convention keywords on an LTCG-internal function.
typedef unsigned short UTF16;
#ifndef CC
#define CC
#endif
UTF16 *CC WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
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
volatile int g0, g1, g2, g3;
__declspec(noinline) void CC F3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void CC F4(int a, int b, int c, int d) { g0 = a; g1 = b; g2 = c; g3 = d; }
__declspec(noinline) void CC F1(int a) { g0 = a; }
struct W { UTF16 s[0x20]; }; W g_w[64]; const UTF16 *g_text[8];
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    WStrNCpy(g_w[1].s, g_text[k & 7], 9);
    F3(0x301, 0x302, 0x303);
    F4(0x401, 0x402, 0x403, 0x404);
    F1(0x101);
}
