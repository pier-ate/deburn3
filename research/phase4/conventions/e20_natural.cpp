// E20: natural source forms that might keep a parameter on the stack without changing the body.
typedef unsigned short UTF16;
struct Range { int n; };
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
#if V == 1
    size--;
    UTF16 *last = dst + size;
#elif V == 2
    UTF16 *last = &dst[size - 1];
#elif V == 3
    UTF16 *last = dst + (size - 1);
#elif V == 4
    size -= 1;
    UTF16 *last = dst + size;
#elif V == 5
    UTF16 *last = dst;
    last += size - 1;
#elif V == 6
    int n = size - 1;
    UTF16 *last = dst + n;
#elif V == 7
    UTF16 *last = (UTF16 *)((char *)dst + size * sizeof(UTF16)) - 1;
#elif V == 8
    UTF16 *last = dst + size - 1;
    if (size <= 0) return dst;
#else
    UTF16 *last = dst + size - 1;
#endif
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
struct W { UTF16 s[0x20]; }; W g_w[64]; const UTF16 *g_text[8];
extern "C" __declspec(dllexport) void HarnessEntry(int k) { WStrNCpy(g_w[1].s, g_text[k & 7], 9); WStrNCpy(g_w[2].s, g_text[3], k); }
