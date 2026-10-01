// E23: compiled-out debug code that mentions a parameter: does it home it in memory?
typedef unsigned short UTF16;
void DebugPrintf(const char *fmt, ...);
inline void TraceRef(const int &) {}
inline void TraceVar(const char *, ...) {}
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
#if V == 1
    (void)&size;
#elif V == 2
    __noop(&size);
#elif V == 3
    __noop(size);
#elif V == 4
    if (0) { int *p = &size; *p = 0; }
#elif V == 5
    TraceRef(size);
#elif V == 6
    TraceVar("%d", size);
#elif V == 7
    (void)sizeof(&size);
#elif V == 8
    __noop("%d", &size);
#elif V == 9
    { const int *volatile p = 0; (void)p; }
#endif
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
struct W { UTF16 s[0x20]; }; W g_w[64]; const UTF16 *g_text[8];
extern "C" __declspec(dllexport) void HarnessEntry(int k) { WStrNCpy(g_w[1].s, g_text[k & 7], 9); WStrNCpy(g_w[2].s, g_text[3], k); }
