// E10: a WStrNCpy-shaped function that is the DFS entry of a cycle (so a caller is compiled first).
typedef unsigned short UTF16;
volatile int g3;
UTF16 g_buf[0x80]; const UTF16 *g_text[8];
void Back(UTF16 *d);
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
#if V == 1
    if (g3) Back(dst);
#endif
    return last;
}
__declspec(noinline) void Back(UTF16 *d) { if (g3 > 1) WStrNCpy(d, g_text[3], 9); g3 = 0; }
#if V == 2
// cycle through a separate caller: Mid -> WStrNCpy is fine, but WStrNCpy -> nothing; Mid <-> Mid2
#endif
extern "C" __declspec(dllexport) void HarnessEntry() { WStrNCpy(g_buf, g_text[1], 0x20); Back(g_buf); }
