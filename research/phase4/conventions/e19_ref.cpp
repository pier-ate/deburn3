// E19: a parameter used through an inlined by-reference helper (address taken, then optimised away).
typedef unsigned short UTF16;
template <class T> inline const T &Ident(const T &x) { return x; }
template <class T> inline T Min2(const T &a, const T &b) { return a < b ? a : b; }
inline int ByPtr(const int *p) { return *p; }
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
#if V == 1
    UTF16 *last = dst + Ident(size) - 1;
#elif V == 2
    UTF16 *last = dst + ByPtr(&size) - 1;
#elif V == 3
    const int &n = size;
    UTF16 *last = dst + n - 1;
#elif V == 4
    int *p = &size;
    UTF16 *last = dst + *p - 1;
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
